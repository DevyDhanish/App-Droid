#include "emulator.hpp"
#include "generated/emulator_controller.grpc.pb.h"
#include <iostream>
#include <limits>
#include <utility>
using android::emulation::control::EmulatorController;
using android::emulation::control::Image;
using android::emulation::control::ImageFormat;

using grpc::ClientContext;
using grpc::Status;

std::shared_ptr<grpc::Channel>
EmulatorGrpcController::CreateChannel (std::string &host_name_port) {
	grpc::ChannelArguments channel_args;
	channel_args.SetMaxReceiveMessageSize (64 * 1024 * 1024);
	channel = grpc::CreateCustomChannel (
	        host_name_port, grpc::InsecureChannelCredentials (), channel_args);
	return channel;
}

void
EmulatorGrpcController::StreamScreenshots (
	        std::shared_ptr<grpc::Channel> channel) {
	// Create the gRPC stub
	std::unique_ptr<EmulatorController::Stub> stub =
	        EmulatorController::NewStub (channel);

	// Configure screenshot format
	ImageFormat request;
	request.set_format (ImageFormat::RGBA8888);
	// Leave dimensions unset so screenshot coordinates match the device's
	// physical display coordinates used by sendTouch.

	// Call server streaming RPC
	std::unique_ptr<grpc::ClientReader<Image>> reader =
	        stub->streamScreenshot (screenshot_context.get (), request);

	Image frame;
	while (reader->Read (&frame)) {
		const int width = static_cast<int> (frame.format ().width ());
		const int height = static_cast<int> (frame.format ().height ());
		if (frame.format ().format () != ImageFormat::RGBA8888 ||
		    width <= 0 || height <= 0 ||
		    static_cast<size_t> (width) >
		            std::numeric_limits<size_t>::max () / 4 / static_cast<size_t> (height) ||
		    frame.image ().size () != static_cast<size_t> (width) * height * 4) {
			std::cerr << "Ignoring screenshot with invalid RGBA dimensions or data\n";
			continue;
		}

		// SDL's RGBA32 texture uses the same row order provided by this stream.
		std::vector<uint8_t> pixels (frame.image ().begin (), frame.image ().end ());

		{
			std::lock_guard<std::mutex> lock (frame_mutex);
			latest_frame.width = width;
			latest_frame.height = height;
			latest_frame.sequence = frame.seq ();
			latest_frame.pixels = std::move (pixels);
		}
	}

	// Finish the RPC
	Status status = reader->Finish ();

	if (!status.ok ()) {
		std::cerr
		        << "Stream failed: "
		        << status.error_message ()
		        << "\n";
	} else {
		std::cout << "Screenshot stream ended\n";
	}
}

void
EmulatorGrpcController::StartScreenshotStream (
	        std::shared_ptr<grpc::Channel> channel) {
	if (screenshot_thread.joinable ())
		return;
	screenshot_context = std::make_unique<grpc::ClientContext> ();
	screenshot_thread = std::thread ([this, channel = std::move (channel)] {
		StreamScreenshots (channel);
	});
}

EmulatorGrpcController::ScreenshotFrame
EmulatorGrpcController::GetLatestFrame () {
	std::lock_guard<std::mutex> lock (frame_mutex);
	return latest_frame;
}

void
EmulatorGrpcController::StopScreenshotStream () {
	if (screenshot_context != nullptr)
		screenshot_context->TryCancel ();
	if (screenshot_thread.joinable ())
		screenshot_thread.join ();
	screenshot_context.reset ();
}

void
EmulatorGrpcController::SendTouch (int x, int y, bool pressed) {
	if (channel == nullptr)
		return;
	auto stub = EmulatorController::NewStub (channel);
	android::emulation::control::TouchEvent request;
	auto *touch = request.add_touches ();
	touch->set_x (x);
	touch->set_y (y);
	touch->set_identifier (0);
	touch->set_pressure (pressed ? 1 : 0);
	google::protobuf::Empty response;
	grpc::ClientContext context;
	const grpc::Status status = stub->sendTouch (&context, request, &response);
	if (!status.ok ())
		std::cerr << "Failed to send touch input: " << status.error_message () << "\n";
}

void
EmulatorGrpcController::SendKey (int usb_scancode, bool pressed) {
	if (channel == nullptr)
		return;
	auto stub = EmulatorController::NewStub (channel);
	android::emulation::control::KeyboardEvent request;
	request.set_codetype (android::emulation::control::KeyboardEvent::Usb);
	request.set_eventtype (
	        pressed ? android::emulation::control::KeyboardEvent::keydown
	                : android::emulation::control::KeyboardEvent::keyup);
	request.set_keycode (usb_scancode);
	google::protobuf::Empty response;
	grpc::ClientContext context;
	const grpc::Status status = stub->sendKey (&context, request, &response);
	if (!status.ok ())
		std::cerr << "Failed to send keyboard input: " << status.error_message () << "\n";
}
