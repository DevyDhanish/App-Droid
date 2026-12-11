
#pragma once

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <errno.h>

#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <optional>
#include <cstdint>

class ProcessManager {
  public:
	using ProcessId = pid_t;

  private:
	std::unordered_map<ProcessId, ProcessId> processes;
	std::mutex mutex;

  public:
	ProcessManager () = default;

	ProcessManager (const ProcessManager &) = delete;
	ProcessManager &operator= (const ProcessManager &) = delete;

	// Start a new process.
	// Returns PID on success, nullopt on failure.
	std::optional<ProcessId> Start (
	        const std::string &programPath,
	        const std::vector<std::string> &args = {}) {
		int pipefd[2];

		if (pipe (pipefd) == -1)
			return std::nullopt;

		// Ensure write end closes automatically on successful exec.
		if (fcntl (pipefd[1], F_SETFD, FD_CLOEXEC) == -1) {
			close (pipefd[0]);
			close (pipefd[1]);
			return std::nullopt;
		}

		pid_t pid = fork ();

		if (pid == -1) {
			close (pipefd[0]);
			close (pipefd[1]);
			return std::nullopt;
		}

		if (pid == 0) {
			// Child process.
			close (pipefd[0]);

			std::vector<char *> argv;
			argv.push_back (const_cast<char *> (programPath.c_str ()));

			for (const auto &arg : args) {
				argv.push_back (const_cast<char *> (arg.c_str ()));
			}

			argv.push_back (nullptr);

			execv (programPath.c_str (), argv.data ());

			// execv failed. Notify parent.
			int error = errno;

			write (pipefd[1], &error, sizeof (error));

			_exit (127);
		}

		// Parent process.
		close (pipefd[1]);

		int error = 0;
		ssize_t bytesRead = read (pipefd[0], &error, sizeof (error));

		close (pipefd[0]);

		if (bytesRead > 0) {
			// Child failed to execute.
			waitpid (pid, nullptr, 0);
			return std::nullopt;
		}

		{
			std::lock_guard<std::mutex> lock (mutex);
			processes[pid] = pid;
		}

		return pid;
	}

	// Check if process is still running.
	bool IsRunning (ProcessId id) {
		std::lock_guard<std::mutex> lock (mutex);

		auto it = processes.find (id);

		if (it == processes.end ())
			return false;

		int status = 0;

		pid_t result = waitpid (id, &status, WNOHANG);

		if (result == 0)
			return true;

		if (result == id || (result == -1 && errno == ECHILD)) {
			processes.erase (it);
			return false;
		}

		return false;
	}

	// Send SIGTERM to process.
	bool Terminate (ProcessId id) {
		std::lock_guard<std::mutex> lock (mutex);

		auto it = processes.find (id);

		if (it == processes.end ())
			return false;

		if (kill (id, SIGTERM) == -1) {
			if (errno == ESRCH) {
				int status = 0;
				waitpid (id, &status, WNOHANG);

				processes.erase (it);
			}

			return false;
		}

		return true;
	}

	// Forcefully kill process.
	bool Kill (ProcessId id) {
		std::lock_guard<std::mutex> lock (mutex);

		auto it = processes.find (id);

		if (it == processes.end ())
			return false;

		if (kill (id, SIGKILL) == -1)
			return false;

		int status = 0;

		// Reap the child.
		waitpid (id, &status, 0);

		processes.erase (it);

		return true;
	}

	// Wait until process exits.
	bool WaitForExit (ProcessId id) {
		std::lock_guard<std::mutex> lock (mutex);

		auto it = processes.find (id);

		if (it == processes.end ())
			return false;

		int status = 0;

		pid_t result;

		do {
			result = waitpid (id, &status, 0);
		} while (result == -1 && errno == EINTR);

		if (result == id) {
			processes.erase (it);
			return true;
		}

		return false;
	}

	// Clean up processes that have exited.
	void Cleanup () {
		std::lock_guard<std::mutex> lock (mutex);

		for (auto it = processes.begin (); it != processes.end ();) {
			int status = 0;

			pid_t result = waitpid (it->first, &status, WNOHANG);

			if (result == it->first ||
			    (result == -1 && errno == ECHILD)) {
				it = processes.erase (it);
			} else {
				++it;
			}
		}
	}

	// Number of tracked processes.
	size_t Count () {
		std::lock_guard<std::mutex> lock (mutex);
		return processes.size ();
	}
};

// Global shared process manager.
inline ProcessManager g_ProcessManager;
