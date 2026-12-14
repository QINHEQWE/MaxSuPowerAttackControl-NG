#pragma once

#include <cstdint>

namespace MaxSuPowerAttackControl::Gate
{
	enum class AttackPhase : std::uint8_t
	{
		None,
		Startup,
		Window,
	};

	// Pure decision/state logic for the 1H forward Simple Power Attack gate.
	// All game-side entry points (animation graph sink, SPA task hook, input sink)
	// run on the game's main thread, so this type is intentionally not synchronized.
	class ForwardAttackGate
	{
	public:
		static constexpr std::uint64_t kResetTimeoutMs = 5000;

		struct Submission
		{
			bool block = false;
			bool bufferOnBlock = false;
			bool dropBuffer = false;
			bool timedOut = false;
		};

		struct Stop
		{
			bool resetComplete = false;
			int  stopCount = 0;
		};

		Submission EvaluateSubmission(AttackPhase a_phase, bool a_oneHanded, bool a_forward, std::uint64_t a_nowMs);
		void       OnAccepted(AttackPhase a_phase, bool a_oneHanded, bool a_forward, std::uint64_t a_nowMs);
		Stop       OnAttackStop();

		bool IsForwardAttackActive() const noexcept { return _active; }
		bool IsWindowPending() const noexcept { return _windowPending; }
		int  StopCount() const noexcept { return _stopCount; }

	private:
		bool          _active = false;
		bool          _windowPending = false;
		int           _stopCount = 0;
		std::uint64_t _attackStartMs = 0;
	};

	inline ForwardAttackGate::Submission ForwardAttackGate::EvaluateSubmission(AttackPhase a_phase, bool a_oneHanded, bool a_forward, std::uint64_t a_nowMs)
	{
		Submission result;
		const bool startup = a_phase == AttackPhase::Startup;
		const bool isNone = a_phase == AttackPhase::None;

		// Any new startup means the previous window/submission is no longer relevant.
		if (startup) {
			_windowPending = false;
			result.dropBuffer = true;
		}

		// Fallback for a missing second attackStop: never lock forward attacks forever.
		if (_active && _attackStartMs != 0 && a_nowMs > _attackStartMs && a_nowMs - _attackStartMs > kResetTimeoutMs) {
			_active = false;
			_stopCount = 0;
			_windowPending = false;
			result.dropBuffer = true;
			result.timedOut = true;
		}

		// Any non-kNone phase: block 1H forward submissions while the tracked attack is active
		// or while the current direction is forward.
		if (a_oneHanded && !isNone && (_active || a_forward)) {
			result.block = true;
			return result;
		}

		// kNone appears at the first attackStop; the behavior graph is only ready at the second.
		if (a_oneHanded && isNone && a_forward && _active) {
			result.block = true;
			result.bufferOnBlock = true;
			return result;
		}

		// Non-startup attack window accepts only one submission until the next startup/reset.
		if (a_phase == AttackPhase::Window && _windowPending) {
			result.block = true;
			return result;
		}

		return result;
	}

	inline void ForwardAttackGate::OnAccepted(AttackPhase a_phase, bool a_oneHanded, bool a_forward, std::uint64_t a_nowMs)
	{
		_windowPending = a_phase == AttackPhase::Window;
		if (a_oneHanded && a_forward) {
			_active = true;
			_stopCount = 0;
			_attackStartMs = a_nowMs;
		}
	}

	inline ForwardAttackGate::Stop ForwardAttackGate::OnAttackStop()
	{
		Stop result;
		if (!_active) {
			return result;
		}
		++_stopCount;
		result.stopCount = _stopCount;
		if (_stopCount >= 2) {
			_active = false;
			_windowPending = false;
			_stopCount = 0;
			result.resetComplete = true;
		}
		return result;
	}
}
