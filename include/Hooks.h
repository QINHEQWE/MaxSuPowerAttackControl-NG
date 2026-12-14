#pragma once


namespace MaxSuPowerAttackControl
{
	class AttackHook
	{
	public:
		static void HookPowerAttack()
		{
			// ProcessButton is vtable slot 0x04 on SE and AE < 1.7.99, and 0x06 on AE >= 1.7.99.
			const auto processAttackSlot = REL::VersionShift(0x4, RE::PlayerInputHandler::kAE1799AddedVFuncCount, SKSE::RUNTIME_SSE_1_7_99);
			REL::Relocation<std::uintptr_t> AttackBlockHandlerVtbl{ RE::VTABLE_AttackBlockHandler[0] };
			_ProcessAttackHook = AttackBlockHandlerVtbl.write_vfunc(processAttackSlot, ProcessAttackHook);
			logger::info("Hook Power Attack Control!");
		}

	private:
		static bool	ProcessAttackHook(RE::AttackBlockHandler* handler, RE::ButtonEvent* a_event, RE::PlayerControlsData* a_data);

		static inline REL::Relocation<decltype(ProcessAttackHook)> _ProcessAttackHook;
	};

	// Optional compatibility layer for one-key power attack plugins (Simple Power Attack,
	// SKSE Power Attack). Those plugins submit a vanilla power attack BGSAction directly
	// instead of going through AttackBlockHandler::ProcessButton.
	//
	// For SimplePowerAttack.dll the submission call site inside its PerformAction lambda is
	// redirected to a gate hook, which:
	//   * syncs the direction global right before the action is processed,
	//   * blocks 1H forward power attack submissions in every non-kNone attack state,
	//   * keeps blocking at kNone until the second attackStop of the tracked forward attack
	//     (the behavior graph is not ready again at the first attackStop),
	//   * buffers one blocked kNone forward press and re-submits it after that reset,
	//   * leaves other directions, two-handed weapons and non-SPA behavior unchanged.
	// If a SimplePowerAttack.dll is found but its call site cannot be located, the gate logs
	// an error and shows an in-game message instead of silently doing nothing.
	// For other one-key mods only a lightweight direction-sync input sink is used.
	// Nothing is installed unless such a plugin is loaded; without one, behavior is unchanged.
	class OneKeyCompat
	{
	public:
		static void InstallIfNeeded();
		static void InstallSinkIfNeeded();
	};
}
