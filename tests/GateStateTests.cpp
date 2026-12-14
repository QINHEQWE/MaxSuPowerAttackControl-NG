#include "ForwardAttackGate.h"

#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace
{
	using MaxSuPowerAttackControl::Gate::AttackPhase;
	using MaxSuPowerAttackControl::Gate::ForwardAttackGate;

	int g_failures = 0;

	void Check(bool a_condition, const char* a_expression, int a_line)
	{
		if (!a_condition) {
			std::fprintf(stderr, "FAIL line %d: %s\n", a_line, a_expression);
			++g_failures;
		}
	}

#define CHECK(expression) Check((expression), #expression, __LINE__)

	AttackPhase PhaseOfREState(int a_state)
	{
		switch (a_state) {
		case 0:
			return AttackPhase::None;
		case 1:
		case 2:
		case 3:
			return AttackPhase::Startup;
		default:
			return AttackPhase::Window;
		}
	}

	// Mirrors RE::ATTACK_STATE_ENUM values: kNone=0, kDraw=1, kSwing=2, kHit=3,
	// kNextAttack=4, kFollowThrough=5, kBash=6.
	void TestTypicalForwardRepeat()
	{
		ForwardAttackGate gate;

		const auto initial = gate.EvaluateSubmission(AttackPhase::None, true, true, 0);
		CHECK(!initial.block);
		CHECK(!initial.bufferOnBlock);
		CHECK(!gate.IsForwardAttackActive());

		gate.OnAccepted(AttackPhase::None, true, true, 0);
		CHECK(gate.IsForwardAttackActive());
		CHECK(!gate.IsWindowPending());
		CHECK(gate.StopCount() == 0);

		// Startup/swing/hit/recovery/follow-through are all blocked for 1H forward.
		for (int state : { 1, 2, 3, 4, 5, 6 }) {
			const auto decision = gate.EvaluateSubmission(PhaseOfREState(state), true, true, 500);
			CHECK(decision.block);
			CHECK(!decision.bufferOnBlock);
		}

		// Releasing W must not bypass the active forward attack via non-forward startup state.
		CHECK(gate.EvaluateSubmission(AttackPhase::Startup, true, false, 600).block);

		// At kNone (first attackStop) a forward press is blocked and buffered.
		const auto early = gate.EvaluateSubmission(AttackPhase::None, true, true, 1391);
		CHECK(early.block);
		CHECK(early.bufferOnBlock);

		// At kNone another direction is not the active forward attack, so it is not buffered.
		// During the active forward attack any 1H non-kNone submission is blocked, regardless of direction.
		CHECK(!gate.EvaluateSubmission(AttackPhase::None, true, false, 1391).block);
		CHECK(gate.EvaluateSubmission(AttackPhase::Startup, true, false, 1391).block);
		CHECK(!gate.EvaluateSubmission(AttackPhase::Startup, false, true, 1391).block);

		// First attackStop does not reset; second does.
		const auto firstStop = gate.OnAttackStop();
		CHECK(firstStop.stopCount == 1);
		CHECK(!firstStop.resetComplete);
		CHECK(gate.IsForwardAttackActive());

		CHECK(gate.EvaluateSubmission(AttackPhase::None, true, true, 1500).block);

		const auto secondStop = gate.OnAttackStop();
		CHECK(secondStop.stopCount == 2);
		CHECK(secondStop.resetComplete);
		CHECK(!gate.IsForwardAttackActive());
		CHECK(gate.StopCount() == 0);

		const auto afterReset = gate.EvaluateSubmission(AttackPhase::None, true, true, 1594);
		CHECK(!afterReset.block);

		// Once the forward attack is fully reset, other directions and 2H remain unblocked.
		CHECK(!gate.EvaluateSubmission(AttackPhase::Startup, true, false, 1600).block);
		CHECK(!gate.EvaluateSubmission(AttackPhase::Startup, false, true, 1600).block);
	}

	void TestWindowPendingOnlyAllowsOneSubmission()
	{
		ForwardAttackGate gate;
		gate.OnAccepted(AttackPhase::Window, true, true, 100);
		CHECK(gate.IsForwardAttackActive());
		CHECK(gate.IsWindowPending());

		const auto second = gate.EvaluateSubmission(AttackPhase::Window, true, true, 200);
		CHECK(second.block);

		// A new startup clears the pending window window and requests a buffer drop.
		const auto startup = gate.EvaluateSubmission(AttackPhase::Startup, true, true, 300);
		CHECK(startup.block);
		CHECK(startup.dropBuffer);
		CHECK(!gate.IsWindowPending());

		// After that, accepting one window submission arms the gate again.
		gate.OnAccepted(AttackPhase::Window, true, true, 400);
		CHECK(gate.IsWindowPending());
		CHECK(gate.EvaluateSubmission(AttackPhase::Window, true, true, 500).block);
	}

	void TestTimeoutBoundary()
	{
		ForwardAttackGate gate;
		gate.OnAccepted(AttackPhase::None, true, true, 1000);

		const auto atBoundary = gate.EvaluateSubmission(AttackPhase::None, true, true, 6000);
		CHECK(atBoundary.block);
		CHECK(atBoundary.bufferOnBlock);
		CHECK(!atBoundary.timedOut);

		const auto afterTimeout = gate.EvaluateSubmission(AttackPhase::None, true, true, 6001);
		CHECK(!afterTimeout.block);
		CHECK(!afterTimeout.bufferOnBlock);
		CHECK(afterTimeout.dropBuffer);
		CHECK(afterTimeout.timedOut);
		CHECK(!gate.IsForwardAttackActive());
		CHECK(gate.StopCount() == 0);
	}

	void TestNonForwardAcceptedDoesNotArmActive()
	{
		ForwardAttackGate gate;
		gate.OnAccepted(AttackPhase::None, true, false, 1000);
		CHECK(!gate.IsForwardAttackActive());
		CHECK(!gate.IsWindowPending());

		const auto next = gate.EvaluateSubmission(AttackPhase::None, true, true, 1100);
		CHECK(!next.block);
	}

	void TestStopsIgnoredWhenNotActive()
	{
		ForwardAttackGate gate;
		CHECK(gate.OnAttackStop().stopCount == 0);
		CHECK(!gate.OnAttackStop().resetComplete);
		CHECK(gate.StopCount() == 0);
	}
}

int main()
{
	TestTypicalForwardRepeat();
	TestWindowPendingOnlyAllowsOneSubmission();
	TestTimeoutBoundary();
	TestNonForwardAcceptedDoesNotArmActive();
	TestStopsIgnoredWhenNotActive();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d check(s) failed\n", g_failures);
		return EXIT_FAILURE;
	}
	std::printf("All ForwardAttackGate tests passed.\n");
	return EXIT_SUCCESS;
}
