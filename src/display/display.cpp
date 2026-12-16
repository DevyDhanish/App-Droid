#include "display.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>
#include <SDL3/SDL.h>

namespace {
struct FrameLayout {
	SDL_FRect source;
	SDL_FRect destination;
	float scale;
};

FrameLayout
GetFrameLayout (
	        SDL_Renderer *renderer,
	        const EmulatorGrpcController::ScreenshotFrame &frame) {
	int output_width = 0;
	int output_height = 0;
	SDL_GetRenderOutputSize (renderer, &output_width, &output_height);
	const int top_inset = static_cast<int> (frame.height * 0.05f);
	const int bottom_inset = static_cast<int> (frame.height * 0.05f);
	const SDL_FRect source {
	        0, static_cast<float> (top_inset),
	        static_cast<float> (frame.width),
	        static_cast<float> (
	                std::max (1, frame.height - top_inset - bottom_inset))};
	const float scale = std::min (
	        static_cast<float> (output_width) / source.w,
	        static_cast<float> (output_height) / source.h);
	const float destination_width = source.w * scale;
	const float destination_height = source.h * scale;
	const SDL_FRect destination {
	        (output_width - destination_width) / 2.0f,
	        (output_height - destination_height) / 2.0f,
	        destination_width, destination_height};
	return {source, destination, scale};
}
}

int
SdlDisplay::Run (
	        EmulatorGrpcController &emulator, AdbController &adb,
	        std::shared_ptr<grpc::Channel> channel) {
	if (!SDL_Init (SDL_INIT_VIDEO)) {
		std::cerr << "Could not initialize SDL: " << SDL_GetError () << "\n";
		return 1;
	}

	if (!SDL_CreateWindowAndRenderer (
	            "Droidlet", 400, 720, SDL_WINDOW_HIDDEN,
	            &window, &renderer)) {
		std::cerr << "Could not create SDL window: " << SDL_GetError () << "\n";
		Destroy ();
		return 1;
	}

	bool running = true;
	bool app_foreground = false;
	auto next_activity_check = std::chrono::steady_clock::now ();
	while (running) {
		SDL_Event event;
		while (SDL_PollEvent (&event)) {
			if (event.type == SDL_EVENT_QUIT)
				running = false;
			else if (app_foreground && window_visible)
				ForwardInput (event, emulator.GetLatestFrame (), emulator);
		}

		const auto now = std::chrono::steady_clock::now ();
		if (now >= next_activity_check) {
			const bool detected_app = adb.IsAppForeground ();
			if (detected_app != app_foreground) {
				app_foreground = detected_app;
				if (app_foreground) {
					rendered_sequence = UINT64_MAX;
					emulator.StartScreenshotStream (channel);
				} else {
					if (mouse_pressed) {
						emulator.SendTouch (last_touch_x, last_touch_y, false);
						mouse_pressed = false;
					}
					emulator.StopScreenshotStream ();
				}
			}
			next_activity_check = now + std::chrono::milliseconds (750);
		}

		if (app_foreground)
			RenderFrame (emulator.GetLatestFrame ());
		else
			std::this_thread::sleep_for (std::chrono::milliseconds (16));
	}

	emulator.StopScreenshotStream ();
	Destroy ();
	return 0;
}

void
SdlDisplay::ForwardInput (
	        const SDL_Event &event,
	        const EmulatorGrpcController::ScreenshotFrame &frame,
	        EmulatorGrpcController &emulator) {
	if (frame.width <= 0 || frame.height <= 0)
		return;

	if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
		if (event.key.scancode != SDL_SCANCODE_UNKNOWN)
			emulator.SendKey (
			        static_cast<int> (event.key.scancode),
			        event.type == SDL_EVENT_KEY_DOWN);
		return;
	}

	float pointer_x = 0;
	float pointer_y = 0;
	bool send_touch = false;
	bool pressed = mouse_pressed;
	if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
	    event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
		if (event.button.button != SDL_BUTTON_LEFT)
			return;
		pointer_x = event.button.x;
		pointer_y = event.button.y;
		pressed = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
		mouse_pressed = pressed;
		send_touch = true;
	} else if (event.type == SDL_EVENT_MOUSE_MOTION &&
	           (event.motion.state & SDL_BUTTON_LMASK) != 0) {
		pointer_x = event.motion.x;
		pointer_y = event.motion.y;
		pressed = true;
		send_touch = true;
	}
	if (!send_touch)
		return;

	float render_x = 0;
	float render_y = 0;
	if (!SDL_RenderCoordinatesFromWindow (
	            renderer, pointer_x, pointer_y, &render_x, &render_y))
		return;
	const FrameLayout layout = GetFrameLayout (renderer, frame);
	if (render_x < layout.destination.x || render_y < layout.destination.y ||
	    render_x >= layout.destination.x + layout.destination.w ||
	    render_y >= layout.destination.y + layout.destination.h)
		return;
	const int image_x = std::clamp (
	        static_cast<int> (
	                (render_x - layout.destination.x) / layout.scale +
	                layout.source.x),
	        0, frame.width - 1);
	const int image_y = std::clamp (
	        static_cast<int> (
	                (render_y - layout.destination.y) / layout.scale +
	                layout.source.y),
	        0, frame.height - 1);
	last_touch_x = image_x;
	last_touch_y = image_y;
	emulator.SendTouch (image_x, image_y, pressed);
}

void
SdlDisplay::RenderFrame (	const EmulatorGrpcController::ScreenshotFrame &frame) {
	if (frame.width <= 0 || frame.height <= 0 || frame.pixels.empty ())
		return;

	if (!frame.pixels.empty () && frame.sequence != rendered_sequence) {
		if (texture == nullptr || texture_width != frame.width ||
		    texture_height != frame.height) {
			if (texture != nullptr)
				SDL_DestroyTexture (texture);
			texture = SDL_CreateTexture (
			        renderer, SDL_PIXELFORMAT_RGBA32,
			        SDL_TEXTUREACCESS_STREAMING, frame.width, frame.height);
			texture_width = frame.width;
			texture_height = frame.height;
		}
		if (texture != nullptr && SDL_UpdateTexture (
		                                  texture, nullptr, frame.pixels.data (),
		                                  frame.width * 4)) {
			rendered_sequence = frame.sequence;
		}
		if (texture != nullptr && !window_visible) {
			SDL_ShowWindow (window);
			window_visible = true;
		}
	}

	const FrameLayout layout = GetFrameLayout (renderer, frame);

	SDL_SetRenderDrawColor (renderer, 0, 0, 0, 255);
	SDL_RenderClear (renderer);
	if (texture != nullptr)
		SDL_RenderTexture (
		        renderer, texture, &layout.source, &layout.destination);
	SDL_RenderPresent (renderer);
}

void
SdlDisplay::Destroy () {
	if (texture != nullptr) {
		SDL_DestroyTexture (texture);
		texture = nullptr;
	}
	if (renderer != nullptr) {
		SDL_DestroyRenderer (renderer);
		renderer = nullptr;
	}
	if (window != nullptr) {
		SDL_DestroyWindow (window);
		window = nullptr;
	}
	SDL_Quit ();
}
