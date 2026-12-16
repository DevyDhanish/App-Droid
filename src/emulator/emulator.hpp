#pragma once

#include "generated/emulator_controller.grpc.pb.h"
#include <grpcpp/grpcpp.h>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class EmulatorGrpcController {
  public:
	struct ScreenshotFrame {
		int width = 0;
		int height = 0;
		uint64_t sequence = 0;
		std::vector<uint8_t> pixels;
	};

	std::shared_ptr<grpc::Channel> CreateChannel (std::string &host_name_port);
	void StartScreenshotStream (std::shared_ptr<grpc::Channel> channel);
	ScreenshotFrame GetLatestFrame ();
	void StopScreenshotStream ();
	void SendTouch (int x, int y, bool pressed);
	void SendKey (int usb_scancode, bool pressed);

  private:
	void StreamScreenshots (std::shared_ptr<grpc::Channel> channel);

	ScreenshotFrame latest_frame;
	std::mutex frame_mutex;
	std::unique_ptr<grpc::ClientContext> screenshot_context;
	std::thread screenshot_thread;
	std::shared_ptr<grpc::Channel> channel;
};
