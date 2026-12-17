#include "DataHandler.h"

namespace MaxSuPowerAttackControl
{

	bool DireHandler::GetKeyHeldDuration(const std::uint32_t a_index, float& result) const
	{
		auto inputMgr = RE::BSInputDeviceManager::GetSingleton();
		if (inputMgr && inputMgr->GetKeyboard() && inputMgr->GetKeyboard()->IsPressed(a_index)) {
			auto* device = static_cast<RE::BSInputDevice*>(inputMgr->GetKeyboard());
			auto& buttons = device->GetRuntimeData().deviceButtons;
			auto  it = buttons.find(a_index);
			if (it != buttons.end() && it->second) {
				result = it->second->heldDownSecs;
				return true;
			}
		}

		return false;
	}

	MovDire DireHandler::PickKeyDirection()
	{
		auto ctrlMap = RE::ControlMap::GetSingleton();

		std::optional<MovDire> pickedDir;
		float recordDur = 0.f;
		for (auto dir : Directions) {
			auto key = ctrlMap->GetMappedKey(dir.second, RE::INPUT_DEVICE::kKeyboard);

			float heldDur;
			if (GetKeyHeldDuration(key, heldDur) && (!pickedDir.has_value() || heldDur <= recordDur)) {
				pickedDir.emplace(dir.first);
				recordDur = heldDur;
				logger::debug("Get a Held Direction Key Index {:x}, Duration {}", key, recordDur);
			}
		}

		return pickedDir.has_value() ? pickedDir.value() : MovDire::kNone;
	}

	const float DireHandler::GetKeyboardDireValue()
	{
		switch (PickKeyDirection()){
		case MovDire::kForward:
			return 1.f;

		case MovDire::kRight:
			return 2.f;

		case MovDire::kBackward:
			return 3.f;

		case MovDire::kLeft:
			return 4.f;

		default:
			return 0.f;
		}
	}




	static float NormalAbsoluteAngle(float angle)
	{
		static const float PI = 3.1415927f;

		while (angle < 0)
			angle += 2 * PI;
		while (angle > 2 * PI)
			angle -= 2 * PI;
		return angle;
	}

	const float DireHandler::GetGamePadDireValue()
	{
		auto inputMgr = RE::BSInputDeviceManager::GetSingleton();

		if (inputMgr && inputMgr->GetGamepad()) {
			auto gamePad = (RE::BSWin32GamepadDevice*)(inputMgr->GetGamepad());

			if (gamePad) {
				logger::debug("Current LX is {}, Current LY is {}", gamePad->GetRuntimeData().currentLX, gamePad->GetRuntimeData().currentLY);

				float dir_xy[2] = { gamePad->GetRuntimeData().currentLX , gamePad->GetRuntimeData().currentLY };
				static const float dir_base[2] = { 0, 1.0f };

				float power = sqrt(std::powf(gamePad->GetRuntimeData().currentLX, 2) + std::powf(gamePad->GetRuntimeData().currentLY, 2));
				logger::debug("Current Power is {}", power);

				float theta = (dir_xy[0] * dir_base[0] + dir_xy[1] * dir_base[1]) / sqrt(dir_xy[0] * dir_xy[0] + dir_xy[1] * dir_xy[1]) / sqrt(dir_base[0] * dir_base[0] + dir_base[1] * dir_base[1]);
				theta = gamePad->GetRuntimeData().currentLX >= 0.f ? std::acos(theta) : -std::acos(theta);
				logger::debug("theta is {}", theta);

				auto dir = NormalAbsoluteAngle(theta);
				dir /= 6.283185f;
				dir += 0.125f;
				dir *= 4.0f;
				dir = fmod(dir, 4.0f);
				dir = floor(dir);
				dir += 1.0f;
				logger::debug("GamePad Direction is {}", dir);

				if (power > padThld)
					return dir;
			}
		}

		return 0.f;
	}





	bool DireHandler::UpdateDirectionValue()
	{
		std::optional<float> dire;

		auto inputMgr = RE::BSInputDeviceManager::GetSingleton();
		if (inputMgr && inputMgr->GetKeyboard() && inputMgr->GetKeyboard()->IsEnabled() && !inputMgr->IsGamepadConnected())
			dire = GetKeyboardDireValue();
		else if (inputMgr && inputMgr->IsGamepadConnected())
			dire = GetGamePadDireValue();

		auto enable_tdm = RE::TESForm::LookupByEditorID<RE::TESGlobal>("TDM_DirectionalMovement");

		if (enable_tdm && enable_tdm->value && dire.has_value() && dire > 0.f) {
			dire = 1.0f;
			logger::debug("TDM Install, Force to Forward Attack!");
		}
		
		auto global = direGlobal->GetForm();
		if (dire.has_value() && global) {
			if (global->value != dire.value()) {
				logger::debug("Set Direction to {} (was {})", dire.value(), global->value);
			}
			global->value = dire.value();
			return true;
		}

		return false;
	}


}
