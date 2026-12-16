#pragma once

#include "emulator/emulator.hpp"
#include "adb/adb.hpp"
#include <SDL3/SDL.h>

class SdlDisplay {
  public:
	int Run (
	        EmulatorGrpcController &emulator, AdbController &adb,
	        std::shared_ptr<grpc::Channel> channel);

  private:
	void RenderFrame (const EmulatorGrpcController::ScreenshotFrame &frame);
	void ForwardInput (
	        const SDL_Event &event,
	        const EmulatorGrpcController::ScreenshotFrame &frame,
	        EmulatorGrpcController &emulator);
	void Destroy ();

	struct SDL_Window *window = nullptr;
	struct SDL_Renderer *renderer = nullptr;
	struct SDL_Texture *texture = nullptr;
	int texture_width = 0;
	int texture_height = 0;
	uint64_t rendered_sequence = UINT64_MAX;
	bool window_visible = false;
	bool mouse_pressed = false;
	int last_touch_x = 0;
	int last_touch_y = 0;
};
