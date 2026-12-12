/*!
@file    FrameBenchmark.h
@brief   Lightweight in-game frame benchmark recorder (header-only).

  F9  start recording / stop recording and save.
      A short beep plays on start and on save. In windowed mode the title bar
      shows "[REC 12s]" while recording (F11 switches window mode).
      If the game closes while recording, the run is saved automatically.

  Output: benchmarks/<before|after>_<yyyymmdd_hhmmss>.csv in the game's working
  directory (the folder that holds Assets). One row per frame:

    t_s              seconds since recording started
    frame_ms         length of the frame
    collision_ms     time spent in CollisionSystem::Update during that frame
    fixed_steps      physics/collision steps run in that frame
    candidate_pairs  broad-phase pairs sent to the narrow phase (all steps that frame)
    colliders        colliders seen by the last collision step
    mem_mb           process working set, sampled every 30 frames
    scene            active scene

  "before"/"after" comes from TUTU_LEGACY_COLLISION in BroadPhaseGrid.h.
  When not recording the only cost is resetting a few counters each frame.
*//*__________________________________________________________________________*/
#pragma once
#include <vector>
#include <string>
#include <chrono>
#include <fstream>
#include <filesystem>
#include <ctime>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <windows.h>
#include <psapi.h>
#pragma comment(lib, "psapi.lib")

namespace FrameBenchmark {

	struct Sample {
		float t, frameMs, collisionMs;
		uint32_t pairs, colliders;
		uint16_t steps, scene;
		float memMB;
	};

	struct State {
		std::vector<Sample> samples;
		std::vector<std::string> scenes;
		std::string tag, info, baseTitle;
		std::chrono::steady_clock::time_point start, titleUntil;
		bool recording = false, tempTitle = false;
		int lastTitleSecond = -1;
		uint16_t lastScene = 0;
		unsigned frameNo = 0;
		float memMB = 0.f;
	};

	inline State& S() { static State s; return s; }

	inline float WorkingSetMB() {
		PROCESS_MEMORY_COUNTERS pmc{};
		if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
			return static_cast<float>(pmc.WorkingSetSize / (1024.0 * 1024.0));
		return 0.f;
	}

	inline void SetTitle(GLFWwindow* w, const std::string& extra) {
		if (w) glfwSetWindowTitle(w, (S().baseTitle + extra).c_str());
	}

	inline uint16_t SceneIndex() {
		State& s = S();
		SceneManager* sm = CEO::Get<SceneManager>();
		if (!sm) return 0;
		const std::string& name = sm->SceneStack().empty() ? sm->BaseScene() : sm->SceneStack().top();
		if (s.lastScene < s.scenes.size() && s.scenes[s.lastScene] == name) return s.lastScene;
		for (size_t i = 0; i < s.scenes.size(); ++i)
			if (s.scenes[i] == name) return s.lastScene = static_cast<uint16_t>(i);
		s.scenes.push_back(name);
		return s.lastScene = static_cast<uint16_t>(s.scenes.size() - 1);
	}

	inline void ResetCounters() {
		CollisionSystem& cs = CollisionSystem::Instance();
		cs.benchUpdateMs = 0.0;
		cs.benchSteps = 0;
		cs.benchCandidatePairs = 0;
	}

	// Writes the current recording to benchmarks/<tag>_<time>.csv. Returns the path.
	inline std::string Save(GLFWwindow* w) {
		State& s = S();
		s.recording = false;
		if (s.samples.empty()) return {};

		std::error_code ec;
		std::filesystem::create_directories("benchmarks", ec);
		std::time_t now = std::time(nullptr);
		std::tm tm{};
		localtime_s(&tm, &now);
		char stamp[32];
		std::strftime(stamp, sizeof(stamp), "%Y%m%d_%H%M%S", &tm);
		const std::string path = "benchmarks/" + s.tag + "_" + stamp + ".csv";

		std::ofstream f(path);
		f << "# TUTU frame benchmark\n"
		  << "# build=" << s.tag << "\n"
		  << "# " << s.info << "\n"
		  << "# recorded=" << stamp << " frames=" << s.samples.size()
		  << " duration_s=" << s.samples.back().t << "\n"
		  << "t_s,frame_ms,collision_ms,fixed_steps,candidate_pairs,colliders,mem_mb,scene\n";
		char line[160];
		for (const Sample& x : s.samples) {
			std::snprintf(line, sizeof(line), "%.4f,%.3f,%.4f,%u,%u,%u,%.1f,",
				x.t, x.frameMs, x.collisionMs, static_cast<unsigned>(x.steps), x.pairs, x.colliders, x.memMB);
			f << line << '"' << s.scenes[x.scene] << "\"\n";
		}
		f.close();

		MessageBeep(MB_ICONASTERISK);
		SetTitle(w, "  [benchmark saved: " + path + "]");
		s.tempTitle = true;
		s.titleUntil = std::chrono::steady_clock::now() + std::chrono::seconds(5);
		return path;
	}

	inline void Start(GLFWwindow* w) {
		State& s = S();
		s.samples.clear();
		s.samples.reserve(60 * 60 * 10);	// ~10 minutes at 60 fps before it has to grow
		s.scenes.clear();
		s.lastScene = 0;
		s.frameNo = 0;
		s.memMB = WorkingSetMB();
		s.start = std::chrono::steady_clock::now();
		s.lastTitleSecond = -1;
		s.tempTitle = false;
		s.recording = true;
		SetTitle(w, "  [REC 0s - F9 to stop]");
		MessageBeep(MB_OK);
	}

	// Call once at startup, after the window exists.
	// tag goes into the file name ("before"/"after"), info into the file header.
	inline void Init(const std::string& windowTitle, const std::string& tag, const std::string& info) {
		State& s = S();
		s.baseTitle = windowTitle;
		s.tag = tag;
		s.info = info;
		std::atexit([] { if (S().recording) Save(nullptr); });	// covers exits that skip the main loop's end
	}

	// Call once per frame, after Input::Update(). frameMs is the previous frame's length;
	// the collision counters hold what that frame did.
	inline void Tick(GLFWwindow* w, double frameMs) {
		State& s = S();
		if (Input::IsKeyPressed(GLFW_KEY_F9)) {
			if (s.recording) Save(w); else Start(w);
			ResetCounters();
			return;
		}
		if (s.recording) {
			CollisionSystem& cs = CollisionSystem::Instance();
			if ((s.frameNo++ % 30) == 0) s.memMB = WorkingSetMB();
			const float t = std::chrono::duration<float>(std::chrono::steady_clock::now() - s.start).count();
			s.samples.push_back({ t, static_cast<float>(frameMs), static_cast<float>(cs.benchUpdateMs),
				static_cast<uint32_t>(cs.benchCandidatePairs), static_cast<uint32_t>(cs.benchColliders),
				static_cast<uint16_t>(cs.benchSteps), SceneIndex(), s.memMB });
			const int sec = static_cast<int>(t);
			if (sec != s.lastTitleSecond) {
				s.lastTitleSecond = sec;
				SetTitle(w, "  [REC " + std::to_string(sec) + "s - F9 to stop]");
			}
		}
		else if (s.tempTitle && std::chrono::steady_clock::now() >= s.titleUntil) {
			s.tempTitle = false;
			SetTitle(w, "");
		}
		ResetCounters();
	}

	// Call when the main loop ends.
	inline void Shutdown(GLFWwindow* w) {
		if (S().recording) Save(w);
	}
}
