#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <imgui.h>
#include <string>
#include <vector>

namespace sabre::debug {

class Profiler {
public:
  struct ScopeEntry {
    const char *name_ptr =
        nullptr; // Fast pointer comparison for string literals
    std::string name;
    double last_ms = 0.0;
    double smoothed_ms = 0.0;
    double max_ms = 0.0;
    uint32_t calls = 0;
  };

  static Profiler &Get() {
    static Profiler instance;
    return instance;
  }

  void BeginFrame() {
    frame_start_ = Clock::now();
    for (auto &entry : entries_) {
      entry.last_ms = 0.0;
      entry.calls = 0;
    }
  }

  void EndFrame() {
    const auto now = Clock::now();
    const double frame_ms =
        std::chrono::duration<double, std::milli>(now - frame_start_).count();

    // Sum all profiled scope durations for this frame
    double work_ms = 0.0;
    for (const auto &entry : entries_) {
      work_ms += entry.last_ms;
    }

    last_frame_ms_ = frame_ms;
    last_work_ms_ = work_ms;

    smoothed_frame_ms_ = (smoothed_frame_ms_ == 0.0)
                             ? frame_ms
                             : (smoothed_frame_ms_ * 0.90 + frame_ms * 0.10);

    smoothed_work_ms_ = (smoothed_work_ms_ == 0.0)
                            ? work_ms
                            : (smoothed_work_ms_ * 0.90 + work_ms * 0.10);

    // Only record plot history when in full UI mode to save memory writes
    if (!low_overhead_mode_) {
      history_[history_offset_] = static_cast<float>(frame_ms);
      history_offset_ = (history_offset_ + 1) % kHistorySize;
    }
  }

  // Zero-allocation lookup using pointer identity first, strcmp fallback second
  void RecordScope(const char *name, double duration_ms) {
    ScopeEntry *found = nullptr;

    for (auto &entry : entries_) {
      if (entry.name_ptr == name || (entry.name_ptr != nullptr &&
                                     std::strcmp(entry.name_ptr, name) == 0)) {
        found = &entry;
        break;
      }
    }

    if (found == nullptr) {
      entries_.push_back(ScopeEntry{name, std::string(name), duration_ms,
                                    duration_ms, duration_ms, 1});
      return;
    }

    found->last_ms += duration_ms;
    found->calls += 1;
    found->smoothed_ms = found->smoothed_ms * 0.85 + found->last_ms * 0.15;
    if (found->last_ms > found->max_ms) {
      found->max_ms = found->last_ms;
    }
  }

  void ResetPeaks() {
    for (auto &entry : entries_) {
      entry.max_ms = entry.last_ms;
    }
  }

  void DrawImGuiWindow(bool *p_open = nullptr) {
    if (!enabled_) {
      return;
    }

    // --- LOW-OVERHEAD (LITE) MODE ---
    // Renders a tiny corner HUD with throttled updates (~4 Hz) and zero
    // tables/plots
    if (low_overhead_mode_) {
      const auto now = Clock::now();
      const double since_ui_ms =
          std::chrono::duration<double, std::milli>(now - last_ui_update_)
              .count();

      if (since_ui_ms >= 250.0 || cached_actual_fps_ == 0.0f) {
        cached_actual_fps_ =
            (smoothed_frame_ms_ > 0.0001)
                ? static_cast<float>(1000.0 / smoothed_frame_ms_)
                : 0.0f;
        cached_theo_fps_ = (smoothed_work_ms_ > 0.0001)
                               ? static_cast<float>(1000.0 / smoothed_work_ms_)
                               : 0.0f;
        cached_work_ms_ = static_cast<float>(smoothed_work_ms_);
        last_ui_update_ = now;
      }

      ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_FirstUseEver);
      ImGui::SetNextWindowBgAlpha(0.75f);
      constexpr ImGuiWindowFlags kLiteFlags =
          ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
          ImGuiWindowFlags_NoSavedSettings |
          ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;

      if (ImGui::Begin("##SabreLiteProfiler", p_open, kLiteFlags)) {
        ImGui::Text("FPS: %.0f  |  Theo: %.0f FPS (%.3f ms)",
                    cached_actual_fps_, cached_theo_fps_, cached_work_ms_);
        ImGui::SameLine();
        if (ImGui::SmallButton("Expand")) {
          low_overhead_mode_ = false;
        }
      }
      ImGui::End();
      return;
    }

    // --- FULL PROFILER MODE ---
    ImGui::SetNextWindowBgAlpha(0.85f);
    ImGui::SetNextWindowSize(ImVec2(390.0f, 320.0f), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Sabre Debug Profiler", p_open)) {
      ImGui::End();
      return;
    }

    const float actual_fps =
        (smoothed_frame_ms_ > 0.0001)
            ? static_cast<float>(1000.0 / smoothed_frame_ms_)
            : 0.0f;
    const float theoretical_fps =
        (smoothed_work_ms_ > 0.0001)
            ? static_cast<float>(1000.0 / smoothed_work_ms_)
            : 0.0f;

    ImGui::Text("Actual: %.1f FPS (%.2f ms)", actual_fps, smoothed_frame_ms_);
    ImGui::Text("Theoretical: %.1f FPS (%.3f ms work)", theoretical_fps,
                smoothed_work_ms_);

    if (ImGui::SmallButton("Lite Mode")) {
      low_overhead_mode_ = true;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Reset Peaks")) {
      ResetPeaks();
    }

    // Reorder circular buffer chronologically for PlotLines
    std::array<float, kHistorySize> ordered{};
    for (size_t i = 0; i < kHistorySize; ++i) {
      ordered[i] = history_[(history_offset_ + i) % kHistorySize];
    }

    ImGui::PlotLines("##FrameTimePlot", ordered.data(),
                     static_cast<int>(kHistorySize), 0, "Frame Time (ms)", 0.0f,
                     33.3f, ImVec2(-1.0f, 60.0f));

    ImGui::Separator();

    if (ImGui::BeginTable("ProfilerScopes", 4,
                          ImGuiTableFlags_BordersInnerV |
                              ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_SizingStretchProp)) {
      ImGui::TableSetupColumn("Section", ImGuiTableColumnFlags_WidthStretch);
      ImGui::TableSetupColumn("Avg (ms)", ImGuiTableColumnFlags_WidthFixed,
                              68.0f);
      ImGui::TableSetupColumn("Peak (ms)", ImGuiTableColumnFlags_WidthFixed,
                              68.0f);
      ImGui::TableSetupColumn("Work %", ImGuiTableColumnFlags_WidthFixed,
                              65.0f);
      ImGui::TableHeadersRow();

      for (const auto &entry : entries_) {
        ImGui::TableNextRow();

        ImGui::TableSetColumnIndex(0);
        if (entry.calls > 1) {
          ImGui::Text("%s (x%u)", entry.name.c_str(), entry.calls);
        } else {
          ImGui::TextUnformatted(entry.name.c_str());
        }

        ImGui::TableSetColumnIndex(1);
        ImGui::Text("%.3f", entry.smoothed_ms);

        ImGui::TableSetColumnIndex(2);
        ImGui::Text("%.3f", entry.max_ms);

        ImGui::TableSetColumnIndex(3);
        const float fraction =
            (smoothed_work_ms_ > 0.0001)
                ? static_cast<float>(std::clamp(
                      entry.smoothed_ms / smoothed_work_ms_, 0.0, 1.0))
                : 0.0f;
        ImGui::ProgressBar(fraction, ImVec2(-1.0f, 14.0f));
      }

      ImGui::EndTable();
    }

    ImGui::End();
  }

  void SetEnabled(bool enabled) { enabled_ = enabled; }
  bool IsEnabled() const { return enabled_; }

  void SetLowOverheadMode(bool enabled) { low_overhead_mode_ = enabled; }
  bool IsLowOverheadMode() const { return low_overhead_mode_; }

private:
  using Clock = std::chrono::high_resolution_clock;
  static constexpr size_t kHistorySize = 120;

  Profiler() = default;

  bool enabled_ = true;
  bool low_overhead_mode_ = false;

  Clock::time_point frame_start_{};
  double last_frame_ms_ = 0.0;
  double smoothed_frame_ms_ = 0.0;

  double last_work_ms_ = 0.0;
  double smoothed_work_ms_ = 0.0;

  // Cached values for throttled Lite Mode rendering
  Clock::time_point last_ui_update_{};
  float cached_actual_fps_ = 0.0f;
  float cached_theo_fps_ = 0.0f;
  float cached_work_ms_ = 0.0f;

  std::array<float, kHistorySize> history_{};
  size_t history_offset_ = 0;

  std::vector<ScopeEntry> entries_;
};

class ScopedTimer {
public:
  explicit ScopedTimer(const char *name)
      : name_(name), start_(std::chrono::high_resolution_clock::now()) {}

  ~ScopedTimer() {
    const auto end = std::chrono::high_resolution_clock::now();
    const double ms =
        std::chrono::duration<double, std::milli>(end - start_).count();
    Profiler::Get().RecordScope(name_, ms);
  }

  ScopedTimer(const ScopedTimer &) = delete;
  ScopedTimer &operator=(const ScopedTimer &) = delete;

private:
  const char *name_;
  std::chrono::high_resolution_clock::time_point start_;
};

} // namespace sabre::debug

#define SABRE_CONCAT_IMPL(x, y) x##y
#define SABRE_CONCAT(x, y) SABRE_CONCAT_IMPL(x, y)
#define SABRE_PROFILE_SCOPE(name)                                              \
  ::sabre::debug::ScopedTimer SABRE_CONCAT(sabre_timer_, __LINE__)(name)
