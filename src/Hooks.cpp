#include "Hooks.h"
#include "DataHandler.h"
#include "ForwardAttackGate.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include <winver.h>

#ifdef min
#	undef min
#endif
#ifdef max
#	undef max
#endif

namespace
{
	namespace Gate = MaxSuPowerAttackControl::Gate;

	// ================= 校准日志 =================

	struct HandWeaponInfo
	{
		bool          equipped = false;
		std::uint32_t weaponType = 0;
		bool          oneHanded = false;
		const char*   weaponClass = "none";
	};

	struct CalibInfo
	{
		int           attackState = -1;
		std::uint32_t weaponType = 0;
		bool          oneHanded = false;
		const char*   weaponClass = "none";
		HandWeaponInfo rightHand;
		HandWeaponInfo leftHand;
	};

	HandWeaponInfo GetHandWeaponInfo(bool a_leftHand)
	{
		HandWeaponInfo info;
		auto*          player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return info;
		}
		auto* form = player->GetEquippedObject(a_leftHand);
		if (!form) {
			return info;
		}
		info.equipped = true;
		auto* weap = form->As<RE::TESObjectWEAP>();
		if (!weap) {
			info.weaponClass = "other";
			return info;
		}
		info.weaponType = static_cast<std::uint32_t>(weap->GetWeaponType());
		info.oneHanded = weap->IsOneHandedSword() || weap->IsOneHandedDagger() || weap->IsOneHandedAxe() || weap->IsOneHandedMace();
		info.weaponClass = info.oneHanded ? "1H" : ((weap->IsTwoHandedSword() || weap->IsTwoHandedAxe()) ? "2H" : "other");
		return info;
	}

	int GetAttackState()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return -1;
		}
		auto* st = player->AsActorState();
		return st ? static_cast<int>(st->GetAttackState()) : -1;
	}

	CalibInfo GetCalibInfo()
	{
		CalibInfo info;
		auto*     player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return info;
		}
		if (auto* st = player->AsActorState()) {
			info.attackState = static_cast<int>(st->GetAttackState());
		}
		info.rightHand = GetHandWeaponInfo(false);
		info.leftHand = GetHandWeaponInfo(true);
		info.weaponType = info.rightHand.weaponType;
		info.oneHanded = info.rightHand.oneHanded;
		info.weaponClass = info.rightHand.weaponClass;
		return info;
	}

	bool IsTdmDirectional()
	{
		auto* g = RE::TESForm::LookupByEditorID<RE::TESGlobal>("TDM_DirectionalMovement");
		return g && g->value != 0.f;
	}

	float GetDirectionGlobalValue()
	{
		auto* g = MaxSuPowerAttackControl::DireHandler::GetSingleton()->direGlobal->GetForm();
		return g ? g->value : -1.f;
	}

	std::uint64_t SinceStartMs()
	{
		static const auto start = ::GetTickCount64();
		return ::GetTickCount64() - start;
	}

	bool IsStartupState(int a_state)
	{
		const auto s = static_cast<RE::ATTACK_STATE_ENUM>(a_state);
		return s == RE::ATTACK_STATE_ENUM::kDraw || s == RE::ATTACK_STATE_ENUM::kSwing || s == RE::ATTACK_STATE_ENUM::kHit;
	}

	Gate::AttackPhase ToGatePhase(int a_state)
	{
		const auto s = static_cast<RE::ATTACK_STATE_ENUM>(a_state);
		if (s == RE::ATTACK_STATE_ENUM::kNone) {
			return Gate::AttackPhase::None;
		}
		if (s == RE::ATTACK_STATE_ENUM::kDraw || s == RE::ATTACK_STATE_ENUM::kSwing || s == RE::ATTACK_STATE_ENUM::kHit) {
			return Gate::AttackPhase::Startup;
		}
		return Gate::AttackPhase::Window;
	}

	void LogCalibEvent(const char* a_source, const RE::ButtonEvent* a_event)
	{
		static int s_logs = 0;
		if (s_logs >= 5000) {
			return;
		}
		++s_logs;
		const auto  info = GetCalibInfo();
		const auto& ue = a_event->QUserEvent();
		const auto* player = RE::PlayerCharacter::GetSingleton();
		const int   attacking = player ? static_cast<int>(player->IsAttacking()) : -1;
		const int   powerAttack = player ? static_cast<int>(player->IsPowerAttacking()) : -1;
		logger::debug("[calib] t={}ms {} ue='{}' value={:.2f} held={:.2f} state={} atk={} pa={} R={}({}) L={}({}) dir={:.0f} tdm={}",
			SinceStartMs(), a_source, ue.c_str() ? ue.c_str() : "", a_event->Value(), a_event->HeldDuration(),
			info.attackState, attacking, powerAttack,
			info.rightHand.weaponClass, info.rightHand.weaponType,
			info.leftHand.weaponClass, info.leftHand.weaponType,
			GetDirectionGlobalValue(), IsTdmDirectional());
	}

	// ================= 前向重击复位追踪与动画事件日志 =================
	// kNone（第一次 attackStop）并不代表向前重击的动作图已经完全复位：
	// 日志中每次完整前向重击在第一次 attackStop 后约 200ms 还会再来一次
	// attackStop；只要在两次之间提交新的前向重击，动作就会变成极短的快速重入。
	// 因此从提交成功开始计数 attackStop，收到第二次才认为可以再次触发。
	Gate::ForwardAttackGate     g_forwardGate;
	int                         g_forwardResetLogs = 0;
	std::atomic<RE::BGSAction*> g_bufferedForwardAction{ nullptr };
	int                         g_bufferLogs = 0;

	bool SpaProcessHook(RE::TESActionData* a_data);

	// ================= 左手快速连击：延迟到动作图真正复位后再触发 =================
	// 日志证据：左手方向重击结束后的第一次 attackStop 之后、第二次 attackStop
	// 之前，引擎虽然已经正确请求了 attackPowerStartInPlaceLeftHand，但动作图
	// 仍没有完成上一次方向重击的复位，结果实际播放的仍是上一次方向的重击动画。
	// 不能只暂存 attackPowerStart*（否则 attackStartLeftHand 已经先启动了普通攻击，
	// 补发重击事件时会变成 DW/Normal 攻击）；也不能整段拦截 ProcessButton（会导致
	// 输入被吞、连击手感变慢）。这里把所有落在左手重击复位窗口内的左攻击启动事件
	// 缓存起来，等第二次 attackStop（动作图真正复位）后再把最后一次请求补发出去。
	std::mutex            g_leftChainMutex;
	bool                  g_leftPowerActive = false;
	int                   g_leftPowerStopCount = 0;
	int                   g_leftGateLogs = 0;
	std::uint64_t         g_leftPowerStartMs = 0;
	bool                  g_leftResetPending = false;
	bool                  g_deferredLeftAttackStart = false;
	std::string           g_deferredLeftPowerEvent;
	std::uint64_t         g_deferredLeftPowerSinceMs = 0;
	bool                  g_waitingForLeftAttackStart = false;
	std::string           g_pendingAfterStartPowerEvent;
	std::uint64_t         g_pendingAfterStartSinceMs = 0;
	// 激进实验版：复位窗口内的 attackStartLeftHand 立即放行，只缓存重击事件。
	// 如果新攻击的 PowerAttack_Start_End 在第二次 attackStop 之前已经出现，
	// 说明动作图已经接受了这次提前放行的攻击，复位完成后直接补发重击事件即可；
	// 否则仍然等新攻击的 PowerAttack_Start_End 再补发。
	bool                  g_leftAggressiveStartForwarded = false;
	bool                  g_leftAggressiveStartAnimSeen = false;
	std::uint64_t         g_leftAggressiveStartMs = 0;
	void                  ReplayDeferredLeftPowerEvent();
	void                  ReplayPostStartLeftPowerEvent();

	void DropBufferedForwardAction(const char* a_reason)
	{
		const auto dropped = g_bufferedForwardAction.exchange(nullptr);
		if (dropped) {
			if (g_bufferLogs < 500) {
				++g_bufferLogs;
				const char* edid = dropped->GetFormEditorID();
				logger::debug("[spa-buffer] dropped action='{}' ({})", edid ? edid : "", a_reason);
			}
		}
	}

	class PlayerAnimationSink final : public RE::BSTEventSink<RE::BSAnimationGraphEvent>
	{
	public:
		RE::BSEventNotifyControl ProcessEvent(const RE::BSAnimationGraphEvent* a_event, RE::BSTEventSource<RE::BSAnimationGraphEvent>*) override
		{
			if (!a_event) {
				return RE::BSEventNotifyControl::kContinue;
			}
			const char* tag = a_event->tag.c_str();
			if (!tag) {
				return RE::BSEventNotifyControl::kContinue;
			}
			const std::string_view sv{ tag };

			if (sv == "attackStop") {
				const auto now = SinceStartMs();
				bool leftResetComplete = false;
				bool scheduleLeftReplay = false;
				{
					std::lock_guard<std::mutex> lock(g_leftChainMutex);
					if (g_leftPowerActive) {
						++g_leftPowerStopCount;
						if (g_leftPowerStopCount >= 2) {
							if (g_deferredLeftAttackStart || !g_deferredLeftPowerEvent.empty()) {
								g_leftResetPending = true;
								scheduleLeftReplay = true;
							}
							// 这一击的生命周期结束：提前放行标记只服务于当前这一击，
							// 复位完成后清掉，后续补发一律走“先 start 再 power”的稳定路径。
							g_leftAggressiveStartForwarded = false;
							g_leftAggressiveStartAnimSeen = false;
							g_leftPowerActive = false;
							g_leftPowerStopCount = 0;
							leftResetComplete = true;
						}
					}
				}
				if (leftResetComplete && g_leftGateLogs < 300) {
					++g_leftGateLogs;
					logger::debug("[left-gate] t={}ms second attackStop -> left reset complete (state={} dir={:.0f})",
						now, GetAttackState(), GetDirectionGlobalValue());
				}
				if (scheduleLeftReplay) {
					ReplayDeferredLeftPowerEvent();
				}
				const auto stop = g_forwardGate.OnAttackStop();
				if (stop.resetComplete) {
					if (g_forwardResetLogs < 400) {
						++g_forwardResetLogs;
						logger::debug("[anim] t={}ms attackStop -> forward reset complete (stops={}, state={} dir={:.0f})",
							now, stop.stopCount, GetAttackState(), GetDirectionGlobalValue());
					}

					// 复位窗口内被拦下的那一次前向重击只缓冲一次，在动作图真正复位的瞬间提交。
					const auto buffered = g_bufferedForwardAction.exchange(nullptr);
					if (buffered) {
						const char* edid = buffered->GetFormEditorID();
						if (g_bufferLogs < 500) {
							++g_bufferLogs;
							logger::debug("[spa-buffer] t={}ms reset complete -> scheduling buffered action='{}'",
								now, edid ? edid : "");
						}
						if (auto* task = SKSE::GetTaskInterface()) {
							task->AddTask([buffered]() {
								auto* player = RE::PlayerCharacter::GetSingleton();
								auto* compat = MaxSuPowerAttackControl::DireHandler::GetSingleton();
								if (!player || !compat) {
									logger::warn("[spa-buffer] player/dire handler missing, dropping buffered action");
									return;
								}
								compat->UpdateDirectionValue();
								const auto  info = GetCalibInfo();
								const bool  oneHanded = info.oneHanded;
								const int   state = info.attackState;
								const float dir = GetDirectionGlobalValue();
								const bool  none = state == static_cast<int>(RE::ATTACK_STATE_ENUM::kNone);
								if (!oneHanded || dir != 1.f || !none || g_forwardGate.IsForwardAttackActive()) {
									logger::debug("[spa-buffer] dropped at submit: 1H={} dir={:.0f} state={} active={}",
										oneHanded, dir, state, g_forwardGate.IsForwardAttackActive());
									return;
								}
								std::unique_ptr<RE::TESActionData> data(RE::TESActionData::Create());
								if (!data) {
									logger::warn("[spa-buffer] TESActionData::Create() failed");
									return;
								}
								data->source = RE::NiPointer<RE::TESObjectREFR>(player);
								data->action = buffered;
								const char* edid = buffered->GetFormEditorID();
								logger::debug("[spa-buffer] submitting at t={}ms state={} dir={:.0f} action='{}'",
									SinceStartMs(), state, dir, edid ? edid : "");
								SpaProcessHook(data.get());
							});
						} else {
							logger::warn("[spa-buffer] GetTaskInterface() returned null, dropping buffered action");
						}
					}
				} else if (stop.stopCount == 1 && g_forwardResetLogs < 400) {
					++g_forwardResetLogs;
					logger::debug("[anim] t={}ms attackStop -> forward stop #1, waiting for reset (state={} dir={:.0f})",
						now, GetAttackState(), GetDirectionGlobalValue());
				}
			}
			if (sv == "PowerAttack_Start_End") {
				bool replayAfterStart = false;
				{
					std::lock_guard<std::mutex> lock(g_leftChainMutex);
					if (g_leftAggressiveStartForwarded && !g_leftAggressiveStartAnimSeen) {
						g_leftAggressiveStartAnimSeen = true;
						if (g_leftGateLogs < 5000) {
							++g_leftGateLogs;
							logger::debug("[left-gate] t={}ms early attackStart new PowerAttack_Start_End seen (started {}ms earlier)",
								SinceStartMs(), SinceStartMs() - g_leftAggressiveStartMs);
						}
					}
					replayAfterStart = g_waitingForLeftAttackStart;
				}
				if (replayAfterStart) {
					ReplayPostStartLeftPowerEvent();
				}
			}

			{
				std::lock_guard<std::mutex> lock(g_leftChainMutex);
				if (g_waitingForLeftAttackStart &&
					SinceStartMs() - g_pendingAfterStartSinceMs > 1500) {
					g_waitingForLeftAttackStart = false;
					g_pendingAfterStartPowerEvent.clear();
					logger::warn("[left-gate] timed out waiting for replayed attack start animation, dropping buffered power event");
				}
			}

			static int s_animLogs = 0;
			if (s_animLogs < 20000) {
				++s_animLogs;
				const auto info = GetCalibInfo();
				const auto* player = RE::PlayerCharacter::GetSingleton();
				const int   attacking = player ? static_cast<int>(player->IsAttacking()) : -1;
				const int   powerAttack = player ? static_cast<int>(player->IsPowerAttacking()) : -1;
				logger::debug("[anim] t={}ms tag='{}' state={} atk={} pa={} R={}({}) L={}({}) dir={:.0f} tdm={}",
					SinceStartMs(), tag, info.attackState, attacking, powerAttack,
					info.rightHand.weaponClass, info.rightHand.weaponType,
					info.leftHand.weaponClass, info.leftHand.weaponType,
					GetDirectionGlobalValue(), IsTdmDirectional());
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	};

	PlayerAnimationSink g_playerAnimSink;
	bool               g_playerAnimSinkRegistered = false;

	// ================= 游戏 -> 动作图 事件追踪 =================
	// attackPowerStart* 是 IDLE 的 ENAM（Anim Event）。它属于游戏发送给
	// 动作图的请求，不会作为 BSAnimationGraphEvent 再发回 sink；要确认引擎
	// 实际选择了哪个方向的 idle，只能在 IAnimationGraphManagerHolder::
	// NotifyAnimationGraph 处观察。
	using NotifyAnimationGraph_t = bool (*)(RE::IAnimationGraphManagerHolder*, const RE::BSFixedString&);

	std::atomic<NotifyAnimationGraph_t> g_originalNotify{ nullptr };
	std::atomic<void*>                  g_playerAnimHolder{ nullptr };
	bool                                g_notifyHookInstalled = false;
	int                                 g_notifyLogs = 0;

	bool NotifyAnimationGraphHook(RE::IAnimationGraphManagerHolder* a_holder, const RE::BSFixedString& a_eventName)
	{
		const auto original = g_originalNotify.load();
		if (!original) {
			return false;
		}
		const char* name = a_eventName.c_str();
		const std::string_view eventName{ name ? name : "" };
		const bool isLeftPowerStart = eventName.rfind("attackPowerStart", 0) == 0 &&
			eventName.size() >= 8 && eventName.substr(eventName.size() - 8) == "LeftHand";
		const bool isLeftAttackStart = eventName == "attackStartLeftHand";
		const bool isOtherAttackStart = eventName.rfind("attackStart", 0) == 0 && !isLeftAttackStart;
		const bool isPlayerHolder = a_holder == g_playerAnimHolder.load();
		if (isPlayerHolder) {
			if (name && g_notifyLogs < 20000) {
				++g_notifyLogs;
				const auto  info = GetCalibInfo();
				const auto* player = RE::PlayerCharacter::GetSingleton();
				const int   attacking = player ? static_cast<int>(player->IsAttacking()) : -1;
				const int   powerAttack = player ? static_cast<int>(player->IsPowerAttacking()) : -1;
				logger::debug("[notify] t={}ms event='{}' state={} atk={} pa={} R={}({}) L={}({}) dir={:.0f} tdm={}",
					SinceStartMs(), name, info.attackState, attacking, powerAttack,
					info.rightHand.weaponClass, info.rightHand.weaponType,
					info.leftHand.weaponClass, info.leftHand.weaponType,
				GetDirectionGlobalValue(), IsTdmDirectional());
			}
		}
		bool deferThis = false;
		bool markActive = false;
		if (isPlayerHolder && (isLeftAttackStart || isLeftPowerStart || isOtherAttackStart)) {
			bool forwardedEarly = false;
			bool deferredNow = false;
			bool deferredStartNow = false;
			bool supersededStale = false;
			int  deferredStops = 0;
			bool deferredPending = false;
			bool deferredStart = false;
			{
				std::lock_guard<std::mutex> lock(g_leftChainMutex);
				if (g_waitingForLeftAttackStart &&
					SinceStartMs() - g_pendingAfterStartSinceMs > 1500) {
					g_waitingForLeftAttackStart = false;
					g_pendingAfterStartPowerEvent.clear();
					logger::warn("[left-gate] timed out waiting for new attack start animation, dropping buffered power event");
				}
				if (g_leftPowerActive && g_leftPowerStopCount < 2 &&
					SinceStartMs() - g_leftPowerStartMs > 5000) {
					logger::warn("[left-gate] t={}ms stale left power tracking cleared after 5000ms (stops={})",
						SinceStartMs(), g_leftPowerStopCount);
					g_leftPowerActive = false;
					g_leftPowerStopCount = 0;
					g_leftResetPending = false;
					g_deferredLeftAttackStart = false;
					g_deferredLeftPowerEvent.clear();
					g_leftAggressiveStartForwarded = false;
					g_leftAggressiveStartAnimSeen = false;
					g_deferredLeftPowerSinceMs = 0;
				}
				if (isOtherAttackStart) {
					// 新的右手/双手攻击请求取代上一击遗留的左手延迟重击请求。
					if (g_waitingForLeftAttackStart || g_leftResetPending ||
						g_deferredLeftAttackStart || !g_deferredLeftPowerEvent.empty()) {
						supersededStale = true;
					}
					g_waitingForLeftAttackStart = false;
					g_pendingAfterStartPowerEvent.clear();
					g_leftResetPending = false;
					g_deferredLeftAttackStart = false;
					g_deferredLeftPowerEvent.clear();
					g_leftAggressiveStartForwarded = false;
					g_leftAggressiveStartAnimSeen = false;
					g_deferredLeftPowerSinceMs = 0;
				} else if (isLeftAttackStart) {
					// 新的左手攻击开始：上一击遗留的等待中重击/延迟请求必须被这次新请求取代，
					// 否则旧攻击的 attackPowerStartInPlaceLeftHand 会被补发进新攻击，出现额外原地重击。
					if (g_waitingForLeftAttackStart || g_leftResetPending ||
						g_deferredLeftAttackStart || !g_deferredLeftPowerEvent.empty()) {
						supersededStale = true;
					}
					g_waitingForLeftAttackStart = false;
					g_pendingAfterStartPowerEvent.clear();
					g_leftResetPending = false;
					g_deferredLeftAttackStart = false;
					g_deferredLeftPowerEvent.clear();
					g_deferredLeftPowerSinceMs = 0;
					if (g_leftPowerActive && g_leftPowerStopCount < 2) {
						const bool canEarlyForward =
							GetAttackState() == static_cast<int>(RE::ATTACK_STATE_ENUM::kNone);
						if (canEarlyForward) {
							// 只在动作图处于 kNone（第一次 attackStop 之后的复位窗口）时提前放行
							// attackStartLeftHand；攻击活跃期间仍先缓存，避免引擎把未真正启动的
							// 重击事件变成 Normal/DW 普攻。
							// 动作图已空闲，上一击的复位不再需要等待：立即结束对上一击的追踪，
							// 让这次新攻击完全按引擎原生流程走（可以正常连按/打断普攻，引擎为它
							// 补发的 attackPowerStart*LeftHand 直接放行并重新开始复位计数）。
							g_leftPowerActive = false;
							g_leftPowerStopCount = 0;
							g_leftResetPending = false;
							g_deferredLeftAttackStart = false;
							g_deferredLeftPowerEvent.clear();
							g_waitingForLeftAttackStart = false;
							g_pendingAfterStartPowerEvent.clear();
							g_leftAggressiveStartForwarded = true;
							g_leftAggressiveStartAnimSeen = false;
							g_leftAggressiveStartMs = SinceStartMs();
							forwardedEarly = true;
						} else {
							// 这一击排队缓存；不要清掉正在播放的提前放行攻击的标记，
							// 它自己的 attackPowerStart* 可能还没到。
							g_deferredLeftAttackStart = true;
							if (g_deferredLeftPowerSinceMs == 0) {
								g_deferredLeftPowerSinceMs = SinceStartMs();
							}
							deferThis = true;
							deferredStartNow = true;
							deferredStops = g_leftPowerStopCount;
							deferredPending = g_leftResetPending;
							deferredStart = true;
						}
					}
				} else { // isLeftPowerStart
					const auto now = SinceStartMs();
					// 引擎刚发出的新重击请求取代上一击正在等待补发的旧请求。
					if (g_waitingForLeftAttackStart) {
						g_waitingForLeftAttackStart = false;
						g_pendingAfterStartPowerEvent.clear();
						supersededStale = true;
					}
					if (g_waitingForLeftAttackStart || g_leftResetPending ||
						(g_leftPowerActive && g_leftPowerStopCount < 2)) {
						g_deferredLeftPowerEvent.assign(eventName);
						if (g_deferredLeftPowerSinceMs == 0) {
							g_deferredLeftPowerSinceMs = now;
						}
						// 重击请求落在上一击的复位窗口内，需要等第二次 attackStop 后
						// 走“先 start 再 power”的稳定路径补发。
						g_leftAggressiveStartForwarded = false;
						g_leftAggressiveStartAnimSeen = false;
						deferThis = true;
						deferredNow = true;
						deferredStops = g_leftPowerStopCount;
						deferredPending = g_leftResetPending;
						deferredStart = false;
					} else {
						markActive = true;
					}
				}
			}
			if (forwardedEarly && g_leftGateLogs < 5000) {
				++g_leftGateLogs;
				logger::debug("[left-gate] t={}ms aggressive early forward 'attackStartLeftHand' (state={} dir={:.0f})",
					SinceStartMs(), GetAttackState(), GetDirectionGlobalValue());
			}
			if (deferredNow && g_leftGateLogs < 5000) {
				++g_leftGateLogs;
				auto* player = RE::PlayerCharacter::GetSingleton();
				logger::debug("[left-gate] t={}ms aggressive deferred power event='{}' state={} atk={} pa={} stops={} pending={} start={} dir={:.0f}",
					SinceStartMs(), name, GetAttackState(),
					player ? static_cast<int>(player->IsAttacking()) : -1,
					player ? static_cast<int>(player->IsPowerAttacking()) : -1,
					deferredStops, deferredPending, deferredStart, GetDirectionGlobalValue());
			}
			if (deferredStartNow && g_leftGateLogs < 5000) {
				++g_leftGateLogs;
				logger::debug("[left-gate] t={}ms deferred 'attackStartLeftHand' during active attack (state={} stops={} pending={} dir={:.0f})",
					SinceStartMs(), GetAttackState(), deferredStops, deferredPending, GetDirectionGlobalValue());
			}
			if (supersededStale && g_leftGateLogs < 5000) {
				++g_leftGateLogs;
				logger::debug("[left-gate] t={}ms new '{}' superseded stale left request (state={} dir={:.0f})",
					SinceStartMs(), name ? name : "", GetAttackState(), GetDirectionGlobalValue());
			}
		}
		if (deferThis) {
			return true;
		}
		const bool ok = original(a_holder, a_eventName);
		if (markActive && ok) {
			std::lock_guard<std::mutex> lock(g_leftChainMutex);
			g_leftPowerActive = true;
			g_leftPowerStopCount = 0;
			g_leftPowerStartMs = SinceStartMs();
			g_leftAggressiveStartForwarded = false;
			g_leftAggressiveStartAnimSeen = false;
		}
		return ok;
	}

	void TryInstallAnimationNotifyHook()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return;
		}
		auto* holder = static_cast<RE::IAnimationGraphManagerHolder*>(player);
		g_playerAnimHolder.store(holder);
		if (g_notifyHookInstalled) {
			return;
		}
		auto** vtable = *reinterpret_cast<void***>(holder);
		if (!vtable || !vtable[1]) {
			return;
		}
		DWORD oldProtect = 0;
		if (!::VirtualProtect(&vtable[1], sizeof(void*), PAGE_READWRITE, &oldProtect)) {
			logger::warn("[notify] VirtualProtect failed, error={}", ::GetLastError());
			return;
		}
		g_originalNotify.store(reinterpret_cast<NotifyAnimationGraph_t>(vtable[1]));
		vtable[1] = reinterpret_cast<void*>(&NotifyAnimationGraphHook);
		::VirtualProtect(&vtable[1], sizeof(void*), oldProtect, &oldProtect);
		g_notifyHookInstalled = true;
		logger::info("[notify] player NotifyAnimationGraph hook installed (vtable=0x{:X}, orig=0x{:X})",
			reinterpret_cast<std::uintptr_t>(vtable), reinterpret_cast<std::uintptr_t>(g_originalNotify.load()));
		logger::info("[left-gate] aggressive mode: attackStartLeftHand is forwarded early; only power-start events are deferred.");
	}

	void ReplayDeferredLeftPowerEvent()
	{
		auto* task = SKSE::GetTaskInterface();
		if (!task) {
			{
				std::lock_guard<std::mutex> lock(g_leftChainMutex);
				g_leftResetPending = false;
				g_deferredLeftAttackStart = false;
				g_deferredLeftPowerEvent.clear();
				g_leftAggressiveStartForwarded = false;
				g_leftAggressiveStartAnimSeen = false;
				g_deferredLeftPowerSinceMs = 0;
			}
			logger::warn("[left-gate] GetTaskInterface() returned null, dropping deferred left attack");
			return;
		}
		task->AddTask([]() {
			std::string  powerEvent;
			bool         needStart = false;
			std::uint64_t deferredSince = 0;
			{
				std::lock_guard<std::mutex> lock(g_leftChainMutex);
				if (!g_leftResetPending) {
					return;
				}
				powerEvent = g_deferredLeftPowerEvent;
				g_deferredLeftPowerEvent.clear();
				needStart = g_deferredLeftAttackStart || !powerEvent.empty();
				g_deferredLeftAttackStart = false;
				deferredSince = g_deferredLeftPowerSinceMs;
				g_deferredLeftPowerSinceMs = 0;
				g_leftResetPending = false;
			}
			if (!needStart) {
				return;
			}
			const auto original = g_originalNotify.load();
			auto*      player = RE::PlayerCharacter::GetSingleton();
			if (!original || !player) {
				logger::warn("[left-gate] original notify/player missing, dropping deferred left attack");
				return;
			}
			auto* holder = static_cast<RE::IAnimationGraphManagerHolder*>(player);
			if (holder != g_playerAnimHolder.load()) {
				logger::warn("[left-gate] animation holder mismatch, dropping deferred left attack");
				return;
			}
			// 必须先把 attackStartLeftHand 还给动作图，再发送 attackPowerStart*：
			// 只补发 attackPowerStart* 时游戏会走 Normal/DW 普攻，而不是重击。
			const bool ok = original(holder, RE::BSFixedString("attackStartLeftHand"));
			if (ok && !powerEvent.empty()) {
				std::lock_guard<std::mutex> lock(g_leftChainMutex);
				g_waitingForLeftAttackStart = true;
				g_pendingAfterStartPowerEvent = powerEvent;
				g_pendingAfterStartSinceMs = SinceStartMs();
			}
			if (g_leftGateLogs < 5000) {
				++g_leftGateLogs;
				logger::debug("[left-gate] t={}ms replayed 'attackStartLeftHand' (waited {}ms), pendingPower='{}', ok={} state={} dir={:.0f}",
					SinceStartMs(), SinceStartMs() - deferredSince, powerEvent, ok,
					GetAttackState(), GetDirectionGlobalValue());
			}
		});
	}

	void ReplayPostStartLeftPowerEvent()
	{
		std::string  powerEvent;
		std::uint64_t waited = 0;
		{
			std::lock_guard<std::mutex> lock(g_leftChainMutex);
			if (!g_waitingForLeftAttackStart) {
				return;
			}
			g_waitingForLeftAttackStart = false;
			powerEvent = g_pendingAfterStartPowerEvent;
			g_pendingAfterStartPowerEvent.clear();
			waited = SinceStartMs() - g_pendingAfterStartSinceMs;
		}
		if (powerEvent.empty()) {
			return;
		}
		auto* task = SKSE::GetTaskInterface();
		if (!task) {
			logger::warn("[left-gate] GetTaskInterface() returned null, dropping post-start '{}'", powerEvent);
			return;
		}
		task->AddTask([powerEvent = std::move(powerEvent), waited]() {
			const auto original = g_originalNotify.load();
			auto*      player = RE::PlayerCharacter::GetSingleton();
			if (!original || !player) {
				logger::warn("[left-gate] original notify/player missing, dropping post-start '{}'", powerEvent);
				return;
			}
			auto* holder = static_cast<RE::IAnimationGraphManagerHolder*>(player);
			if (holder != g_playerAnimHolder.load()) {
				logger::warn("[left-gate] animation holder mismatch, dropping post-start '{}'", powerEvent);
				return;
			}
			const bool isPowerStart = powerEvent.rfind("attackPowerStart", 0) == 0 &&
				powerEvent.size() >= 8 && powerEvent.substr(powerEvent.size() - 8) == "LeftHand";
			const bool ok = original(holder, RE::BSFixedString(powerEvent.c_str()));
			if (ok && isPowerStart) {
				std::lock_guard<std::mutex> lock(g_leftChainMutex);
				g_leftPowerActive = true;
				g_leftPowerStopCount = 0;
				g_leftPowerStartMs = SinceStartMs();
			}
			if (g_leftGateLogs < 5000) {
				++g_leftGateLogs;
				logger::debug("[left-gate] t={}ms replayed post-start '{}' (waited {}ms) ok={} state={} dir={:.0f}",
					SinceStartMs(), powerEvent, waited, ok, GetAttackState(), GetDirectionGlobalValue());
			}
		});
	}

	void TryRegisterPlayerAnimSink()
	{
		TryInstallAnimationNotifyHook();
		if (g_playerAnimSinkRegistered) {
			return;
		}
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return;
		}
		if (player->AddAnimationGraphEventSink(&g_playerAnimSink)) {
			g_playerAnimSinkRegistered = true;
			logger::info("[anim] player animation event sink registered");
		}
	}

	// ================= 动作层：拦截 Simple Power Attack 提交的 PowerAttack =================
	using ProcessAction_t = bool (*)(RE::TESActionData*);

	REL::Relocation<ProcessAction_t> g_realActionProcess{ REL::RelocationID(40551, 41557) };
	int                              g_spaAllowedCount = 0;
	int                              g_spaBlockedCount = 0;
	int                              g_spaCallCount = 0;

	bool SpaProcessHook(RE::TESActionData* a_data)
	{
		++g_spaCallCount;
		TryRegisterPlayerAnimSink();

		// 在这里同步方向全局。SPA 不经过 AttackBlockHandler，输入事件顺序不可靠；
		// 真正执行动作前读取当前按键状态才和 ESP 里的条件判断保持一致。
		if (auto* compat = MaxSuPowerAttackControl::DireHandler::GetSingleton()) {
			compat->UpdateDirectionValue();
		}

		const auto  info = GetCalibInfo();
		const bool  oneHanded = info.oneHanded;
		const float dir = GetDirectionGlobalValue();
		const bool  forward = dir == 1.f;
		const bool  startup = IsStartupState(info.attackState);
		const auto  phase = ToGatePhase(info.attackState);
		const auto  now = SinceStartMs();

		const auto decision = g_forwardGate.EvaluateSubmission(phase, oneHanded, forward, now);
		if (decision.dropBuffer) {
			if (decision.timedOut) {
				logger::warn("[spa-gate] forward reset tracking timed out after {}ms, clearing", Gate::ForwardAttackGate::kResetTimeoutMs);
				DropBufferedForwardAction("reset timeout");
			} else {
				DropBufferedForwardAction("another attack started before the reset");
			}
		}

		if (decision.block) {
			++g_spaBlockedCount;
			// state==kNone 且仍处于前向复位窗口（第一次 attackStop 之后、第二次之前）：
			// 这次按键就是“按早了”的那一次，缓冲起来等复位完成自动提交。
			if (decision.bufferOnBlock && a_data && a_data->action) {
				const auto* previous = g_bufferedForwardAction.exchange(a_data->action);
				if (g_bufferLogs < 500) {
					++g_bufferLogs;
					const char* edid = a_data->action->GetFormEditorID();
					const char* prev = previous ? previous->GetFormEditorID() : nullptr;
					logger::debug("[spa-buffer] t={}ms queued action='{}' replaced='{}' state=0 stops={}",
						now, edid ? edid : "", prev ? prev : "", g_forwardGate.StopCount());
				}
			}
			if (g_spaBlockedCount <= 400 || g_spaBlockedCount % 10 == 0) {
				logger::debug("[spa-gate] BLOCK #{} t={}ms state={} 1H={} dir={:.0f} active={} pending={} stops={} (allowed={}, blocked={})",
					g_spaCallCount, now, info.attackState, oneHanded, dir,
					decision.timedOut ? false : g_forwardGate.IsForwardAttackActive(), g_forwardGate.IsWindowPending(), g_forwardGate.StopCount(),
					g_spaAllowedCount, g_spaBlockedCount);
			}
			return false;
		}

		const bool ok = g_realActionProcess(a_data);
		++g_spaAllowedCount;

		if (ok) {
			// 如果有别的动作成功提交，已经缓冲的前向按键不再适用于新的动作图状态。
			DropBufferedForwardAction("another action was accepted");
			g_forwardGate.OnAccepted(phase, oneHanded, forward, SinceStartMs());
		}

		if (g_spaAllowedCount <= 2000) {
			auto*       action = a_data ? a_data->action : nullptr;
			const char* edid = action ? action->GetFormEditorID() : nullptr;
			logger::debug("[spa-gate] allow #{} t={}ms state={} startup={} 1H={} dir={:.0f} action='{}' ok={} -> active={} pending={} stops={}",
				g_spaCallCount, now, info.attackState, startup, oneHanded, dir, edid ? edid : "", ok,
				g_forwardGate.IsForwardAttackActive(), g_forwardGate.IsWindowPending(), g_forwardGate.StopCount());
		}
		return ok;
	}

	// ================= 在 SPA 的 PerformAction lambda 中定位 Process 调用点并改写 =================
	// SPA 代码形态（SimplePowerAttack 1.0.0.0 / 1.6.1170 AE 已验证；重定位 ID 与栈偏移不参与匹配）：
	//   mov qword ptr [rsp+30h], 9E67h
	//   mov qword ptr [rsp+38h], 0A255h
	//   mov qword ptr [rsp+40h], 9E67h
	//   lea rcx, [rsp+30h]
	//   call RelocationID::address
	//   mov rcx, rbx
	//   call rax              <- 调用 TESActionData::Process
	// 把 call RelocationID::address 改成跳到附近 stub，stub 直接返回我们的 hook 地址，
	// 于是后面的 call rax 就会调用 SpaProcessHook(a_data)。
	std::uintptr_t FindSpaProcessCallSite(HMODULE a_module)
	{
		auto* base = reinterpret_cast<std::uint8_t*>(a_module);
		if (!base) {
			return 0;
		}
		auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
		if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
			return 0;
		}
		auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
		if (nt->Signature != IMAGE_NT_SIGNATURE) {
			return 0;
		}

		static constexpr std::uint8_t kPattern[] = {
			0x48, 0xC7, 0x44, 0x24, 0x00, 0x00, 0x00, 0x00, 0x00,
			0x48, 0xC7, 0x44, 0x24, 0x00, 0x00, 0x00, 0x00, 0x00,
			0x48, 0xC7, 0x44, 0x24, 0x00, 0x00, 0x00, 0x00, 0x00,
			0x48, 0x8D, 0x4C, 0x24, 0x00,
			0xE8, 0x00, 0x00, 0x00, 0x00,
			0x48, 0x8B, 0xCB, 0xFF, 0xD0
		};
		static constexpr std::uint8_t kMask[] = {
			1, 1, 1, 1, 0, 0, 0, 0, 0,
			1, 1, 1, 1, 0, 0, 0, 0, 0,
			1, 1, 1, 1, 0, 0, 0, 0, 0,
			1, 1, 1, 1, 0,
			1, 0, 0, 0, 0,
			1, 1, 1, 1, 1
		};
		constexpr std::size_t kPatternSize = sizeof(kPattern);
		constexpr std::size_t kCallOffset = 32;  // kPattern[kCallOffset] == 0xE8

		const auto moduleStart = reinterpret_cast<std::uintptr_t>(base);
		const auto moduleEnd = moduleStart + nt->OptionalHeader.SizeOfImage;
		std::uintptr_t candidate = 0;
		std::size_t    candidateCount = 0;

		auto* section = IMAGE_FIRST_SECTION(nt);
		for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
			if (!(section->Characteristics & IMAGE_SCN_MEM_EXECUTE)) {
				continue;
			}
			if (section->Misc.VirtualSize < kPatternSize) {
				continue;
			}
			const auto sectionStart = reinterpret_cast<std::uintptr_t>(base) + section->VirtualAddress;
			const auto sectionEnd = sectionStart + section->Misc.VirtualSize;
			const auto* p = reinterpret_cast<const std::uint8_t*>(sectionStart);
			const auto* end = reinterpret_cast<const std::uint8_t*>(sectionEnd) - kPatternSize;
			for (; p <= end; ++p) {
				bool match = true;
				for (std::size_t j = 0; j < kPatternSize; ++j) {
					if (kMask[j] && p[j] != kPattern[j]) {
						match = false;
						break;
					}
				}
				if (match) {
					const auto callSite = reinterpret_cast<std::uintptr_t>(p + kCallOffset);
					const auto relTarget = callSite + 5 + *reinterpret_cast<const std::int32_t*>(callSite + 1);
					if (relTarget < moduleStart || relTarget >= moduleEnd) {
						continue;
					}
					if (!candidate) {
						candidate = callSite;
					}
					++candidateCount;
				}
			}
		}
		if (candidateCount != 1) {
			if (candidateCount > 1) {
				logger::warn("[spa-gate] found {} candidate SPA Process call sites, expected exactly 1; refusing to patch", candidateCount);
			}
			return 0;
		}
		return candidate;
	}

	void* AllocateNear(std::uintptr_t a_target, std::size_t a_size)
	{
		SYSTEM_INFO si{};
		::GetSystemInfo(&si);
		const auto gran = static_cast<std::uintptr_t>(si.dwAllocationGranularity);
		const auto minApp = reinterpret_cast<std::uintptr_t>(si.lpMinimumApplicationAddress);
		const auto maxApp = reinterpret_cast<std::uintptr_t>(si.lpMaximumApplicationAddress);
		constexpr std::uintptr_t kWindow = 0x70000000ULL;  // 必须留在 rel32 ±2GB 范围内
		const auto low = a_target > kWindow ? std::max(minApp, a_target - kWindow) : minApp;
		const auto high = std::min(maxApp, a_target + kWindow);

		auto tryRegion = [&](std::uintptr_t a_begin, std::uintptr_t a_end) -> void* {
			std::uintptr_t candidate = (a_begin + gran - 1) & ~(gran - 1);
			for (int i = 0; i < 64 && candidate + a_size <= a_end; ++i, candidate += gran) {
				if (void* mem = ::VirtualAlloc(reinterpret_cast<void*>(candidate), a_size, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) {
					return mem;
				}
			}
			return nullptr;
		};

		// 向上扫描
		{
			std::uintptr_t addr = (a_target + gran - 1) & ~(gran - 1);
			while (addr < high) {
				MEMORY_BASIC_INFORMATION mbi{};
				if (!::VirtualQuery(reinterpret_cast<void*>(addr), &mbi, sizeof(mbi))) {
					break;
				}
				const auto regionBase = reinterpret_cast<std::uintptr_t>(mbi.BaseAddress);
				const auto regionEnd = regionBase + mbi.RegionSize;
				if (mbi.State == MEM_FREE) {
					const auto a = std::max(addr, regionBase);
					const auto b = std::min(high, regionEnd);
					if (a < b) {
						if (void* mem = tryRegion(a, b)) {
							return mem;
						}
					}
				}
				if (regionEnd <= addr) {
					break;
				}
				addr = (regionEnd + gran - 1) & ~(gran - 1);
			}
		}

		// 向下扫描
		{
			std::uintptr_t end = a_target & ~(gran - 1);
			while (end > low) {
				MEMORY_BASIC_INFORMATION mbi{};
				if (!::VirtualQuery(reinterpret_cast<void*>(end - 1), &mbi, sizeof(mbi))) {
					break;
				}
				const auto regionBase = reinterpret_cast<std::uintptr_t>(mbi.BaseAddress);
				const auto regionEnd = regionBase + mbi.RegionSize;
				if (mbi.State == MEM_FREE) {
					const auto a = std::max(low, regionBase);
					const auto b = std::min(end, regionEnd);
					if (a < b) {
						if (void* mem = tryRegion(a, b)) {
							return mem;
						}
					}
				}
				if (regionBase >= end) {
					break;
				}
				end = regionBase;
			}
		}

		return nullptr;
	}

	bool PatchSpaProcessCall(std::uintptr_t a_callSite)
	{
		if (!a_callSite) {
			return false;
		}
		auto* site = reinterpret_cast<std::uint8_t*>(a_callSite);
		if (site[0] != 0xE8) {
			logger::error("[spa-gate] unexpected opcode 0x{:02X} at 0x{:X}", site[0], a_callSite);
			return false;
		}

		const auto oldTarget = a_callSite + 5 + *reinterpret_cast<const std::int32_t*>(site + 1);

		void* stub = AllocateNear(a_callSite, 0x1000);
		if (!stub) {
			logger::error("[spa-gate] failed to allocate near stub for 0x{:X}", a_callSite);
			return false;
		}

		// 48 B8 <imm64> C3 : mov rax, &SpaProcessHook ; ret
		std::uint8_t stubCode[12] = { 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xC3 };
		const auto hookAddr = reinterpret_cast<std::uintptr_t>(&SpaProcessHook);
		std::memcpy(stubCode + 2, &hookAddr, sizeof(hookAddr));
		std::memcpy(stub, stubCode, sizeof(stubCode));
		::FlushInstructionCache(::GetCurrentProcess(), stub, sizeof(stubCode));

		const auto rel = static_cast<std::intptr_t>(reinterpret_cast<std::uintptr_t>(stub)) - static_cast<std::intptr_t>(a_callSite + 5);
		if (rel < INT32_MIN || rel > INT32_MAX) {
			logger::error("[spa-gate] stub 0x{:X} out of rel32 range from 0x{:X}", reinterpret_cast<std::uintptr_t>(stub), a_callSite);
			return false;
		}

		DWORD oldProtect = 0;
		if (!::VirtualProtect(site, 5, PAGE_EXECUTE_READWRITE, &oldProtect)) {
			logger::error("[spa-gate] VirtualProtect failed at 0x{:X} (err={})", a_callSite, ::GetLastError());
			return false;
		}
		const auto rel32 = static_cast<std::int32_t>(rel);
		std::memcpy(site + 1, &rel32, sizeof(rel32));
		::FlushInstructionCache(::GetCurrentProcess(), site, 5);
		DWORD dummy = 0;
		::VirtualProtect(site, 5, oldProtect, &dummy);

		logger::info("[spa-gate] patched SPA Process call at 0x{:X}: old relocation target 0x{:X} -> stub 0x{:X} -> hook 0x{:X}",
			a_callSite, oldTarget, reinterpret_cast<std::uintptr_t>(stub), hookAddr);
		return true;
	}

	bool g_spaGateInstalled = false;
	bool g_gateAttempted = false;

	std::string GetSpaFileVersion(HMODULE a_module)
	{
		wchar_t path[MAX_PATH]{};
		if (!::GetModuleFileNameW(a_module, path, MAX_PATH)) {
			return "unknown";
		}
		DWORD       handle = 0;
		const DWORD size = ::GetFileVersionInfoSizeW(path, &handle);
		if (size == 0) {
			return "unknown";
		}
		std::vector<std::byte> data(size);
		if (!::GetFileVersionInfoW(path, 0, size, data.data())) {
			return "unknown";
		}
		VS_FIXEDFILEINFO* info = nullptr;
		UINT              len = 0;
		if (!::VerQueryValueW(data.data(), L"\\", reinterpret_cast<void**>(&info), &len) || !info) {
			return "unknown";
		}
		char buf[64]{};
		std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u",
			static_cast<unsigned>(HIWORD(info->dwFileVersionMS)),
			static_cast<unsigned>(LOWORD(info->dwFileVersionMS)),
			static_cast<unsigned>(HIWORD(info->dwFileVersionLS)),
			static_cast<unsigned>(LOWORD(info->dwFileVersionLS)));
		return buf;
	}

	void ReportSpaGateFailure(const std::string& a_detail)
	{
		logger::error("[spa-gate] {}", a_detail);
		if (auto* console = RE::ConsoleLog::GetSingleton()) {
			console->Print("MaxSuPowerAttackControl: SimplePowerAttack hook failed - %s", a_detail.c_str());
		}
		RE::DebugMessageBox(
			"MaxSuPowerAttackControl: SimplePowerAttack hook could not be installed.\n"
			"The one-key forward power attack fix is NOT active.\n"
			"See Documents/My Games/Skyrim Special Edition/SKSE/MaxSuPowerAttackControl.log");
	}

	bool InstallSpaGate()
	{
		HMODULE spa = ::GetModuleHandleA("SimplePowerAttack.dll");
		if (!spa) {
			return false;
		}
		const auto spaVersion = GetSpaFileVersion(spa);
		logger::info("[spa-gate] SimplePowerAttack.dll detected: version={}, base=0x{:X}",
			spaVersion.c_str(), reinterpret_cast<std::uintptr_t>(spa));
		const auto callSite = FindSpaProcessCallSite(spa);
		if (!callSite) {
			ReportSpaGateFailure("Process call pattern was not found (unsupported SimplePowerAttack version " + spaVersion + "?)");
			return false;
		}
		if (!PatchSpaProcessCall(callSite)) {
			ReportSpaGateFailure("failed to patch SPA Process call site (see log above)");
			return false;
		}
		g_spaGateInstalled = true;
		logger::info("[spa-gate] installed: SPA version={}, base=0x{:X}, real Process=0x{:X}",
			spaVersion.c_str(), reinterpret_cast<std::uintptr_t>(spa), g_realActionProcess.address());
		TryRegisterPlayerAnimSink();
		return true;
	}

	// ================= 全局方向同步输入监听 =================
	// 方向变量不能只在攻击按钮事件里更新：左手排队攻击可能在释放方向键之后
	// 才真正开始，届时如果只依赖攻击事件，变量里还会残留上一次的方向。
	// 预置输入监听会先于玩家输入处理器收到键鼠/手柄事件，让方向变量始终跟随
	// 当前实际按住的移动键；AttackBlockHandler 钩子仍然保留作为攻击时的兜底。
	class DirectionOnlyInputSink final : public RE::BSTEventSink<RE::InputEvent*>
	{
	public:
		RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_events, RE::BSTEventSource<RE::InputEvent*>*) override
		{
			TryRegisterPlayerAnimSink();
			if (a_events) {
				for (auto* event = *a_events; event; event = event->next) {
					const auto type = event->GetEventType();
					if (type == RE::INPUT_EVENT_TYPE::kButton || type == RE::INPUT_EVENT_TYPE::kThumbstick) {
						if (auto* compat = MaxSuPowerAttackControl::DireHandler::GetSingleton()) {
							compat->UpdateDirectionValue();
						}
						static int s_inputLogs = 0;
						if (s_inputLogs < 20000) {
							++s_inputLogs;
							const auto info = GetCalibInfo();
							if (auto* button = event->AsButtonEvent()) {
								const auto& ue = button->QUserEvent();
								if (button->IsDown() || button->IsUp()) {
									logger::debug("[input] t={}ms {} dev={} code=0x{:X} val={:.2f} held={:.2f} ue='{}' state={} R={}({}) L={}({}) dir={:.0f} tdm={}",
										SinceStartMs(), button->IsDown() ? "DOWN" : "UP",
										static_cast<int>(event->GetDevice()), button->GetIDCode(),
										button->Value(), button->HeldDuration(), ue.c_str() ? ue.c_str() : "",
										info.attackState,
										info.rightHand.weaponClass, info.rightHand.weaponType,
										info.leftHand.weaponClass, info.leftHand.weaponType,
										GetDirectionGlobalValue(), IsTdmDirectional());
								}
							} else {
								const auto& ue = event->QUserEvent();
								logger::debug("[input] t={}ms THUMB dev={} ue='{}' state={} dir={:.0f} tdm={}",
									SinceStartMs(), static_cast<int>(event->GetDevice()), ue.c_str() ? ue.c_str() : "",
									info.attackState, GetDirectionGlobalValue(), IsTdmDirectional());
							}
						}
					}
				}
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	};

	DirectionOnlyInputSink g_directionOnlySink;
	bool                  g_directionSinkInstalled = false;
}

namespace MaxSuPowerAttackControl
{
	bool AttackHook::ProcessAttackHook(RE::AttackBlockHandler* handler, RE::ButtonEvent* a_event, RE::PlayerControlsData* a_data)
	{
		const auto* userEvents = RE::UserEvents::GetSingleton();
		const bool  isAttackEvent = a_event && userEvents &&
		       (a_event->QUserEvent() == userEvents->rightAttack || a_event->QUserEvent() == userEvents->leftAttack || a_event->QUserEvent() == userEvents->dualAttack);
		if (handler->IsInputEventHandlingEnabled() && RE::ControlMap::GetSingleton()->IsFightingControlsEnabled() && isAttackEvent) {
			TryRegisterPlayerAnimSink();
			DireHandler::GetSingleton()->UpdateDirectionValue();
			LogCalibEvent("hook", a_event);
		}

		return _ProcessAttackHook(handler, a_event, a_data);
	}

	void OneKeyCompat::InstallIfNeeded()
	{
		TryRegisterPlayerAnimSink();
		if (g_spaGateInstalled || g_gateAttempted) {
			return;
		}
		if (::GetModuleHandleA("SimplePowerAttack.dll")) {
			g_gateAttempted = true;
			logger::info("Detected SimplePowerAttack.dll, installing SPA Process gate.");
			InstallSpaGate();
			return;
		}
		if (::GetModuleHandleA("SKSEPowerAttack.dll")) {
			logger::info("Detected SKSEPowerAttack.dll, enable one key power attack compatibility (direction sync only).");
		}
	}

	void OneKeyCompat::InstallSinkIfNeeded()
	{
		TryRegisterPlayerAnimSink();
		if (g_directionSinkInstalled) {
			return;
		}
		auto* inputManager = RE::BSInputDeviceManager::GetSingleton();
		if (!inputManager) {
			logger::error("Input Device Manager Not Found, direction sync input sink disabled!");
			return;
		}
		inputManager->PrependEventSink(&g_directionOnlySink);
		g_directionSinkInstalled = true;
		logger::info("Registered continuous direction-sync input sink.");
	}

}
