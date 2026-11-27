#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <ios>
#include <vector>

#include <fmt/format.h>
#include <imgui.h>
#include <implot.h>

#include "render.h"

void WindowClass::draw(std::string_view label) {
  constexpr static ImGuiWindowFlags window_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar |
      ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoBackground |
      ImGuiWindowFlags_MenuBar;

  constexpr static auto window_size = ImVec2(800.0F, 600.0F);
  constexpr static auto window_pos = ImVec2(0.0F, 0.0F);
  ImGui::SetNextWindowSize(window_size);
  ImGui::SetNextWindowPos(window_pos);
  ImGui::Begin(label.data(), nullptr, window_flags);

  drawDateCombo();
  ImGui::Separator();
  drawCalendar();
  ImGui::Separator();
  drawMeetingList();

  if (addMeetingWindowOpen) {
    drawAddMeetingWindow();
  }

  ImGui::End();
}

void WindowClass::drawDateCombo() {
  ImGui::Text("Select a date:");
  ImGui::PushItemWidth(50);

  if (ImGui::BeginCombo("##day", std::to_string(selectedDay).data())) {
    for (std::uint64_t day_idx = 1; day_idx <= 31; day_idx++) {
      const std::chrono::year_month_day curr_date = std::chrono::year_month_day(
          std::chrono::year(selectedYear), std::chrono::month(selectedMonth),
          std::chrono::day(day_idx));

      if (!curr_date.ok()) {
        break;
      }
      if (ImGui::Selectable(std::to_string(day_idx).data(),
                            day_idx == selectedDay)) {
        selectedDay = day_idx;
        selectedDate = curr_date;
      }
    }
    ImGui::EndCombo();
  }

  ImGui::SameLine();
  ImGui::PopItemWidth();
  ImGui::PushItemWidth(100);

  if (ImGui::BeginCombo("##month", monthNames[selectedMonth - 1].data())) {
    for (std::uint64_t month_idx = 1; month_idx <= 12; month_idx++) {
      const std::chrono::year_month_day curr_date = std::chrono::year_month_day(
          std::chrono::year(selectedYear), std::chrono::month(month_idx),
          std::chrono::day(selectedDay));

      if (!curr_date.ok()) {
        break;
      }
      if (ImGui::Selectable(monthNames[month_idx - 1].data(),
                            month_idx == selectedMonth)) {
        selectedMonth = month_idx;
        selectedDate = curr_date;
      }
    }
    ImGui::EndCombo();
  }

  ImGui::SameLine();
  ImGui::PopItemWidth();
  ImGui::PushItemWidth(60);

  if (ImGui::BeginCombo("##year", std::to_string(selectedYear).data())) {
    for (std::uint64_t year_idx = minYear; year_idx <= maxYear; year_idx++) {
      const std::chrono::year_month_day curr_date = std::chrono::year_month_day(
          std::chrono::year(year_idx), std::chrono::month(selectedMonth),
          std::chrono::day(selectedDay));

      if (!curr_date.ok()) {
        break;
      }
      if (ImGui::Selectable(std::to_string(year_idx).data(),
                            year_idx == selectedYear)) {
        selectedYear = year_idx;
        selectedDate = curr_date;
      }
    }
    ImGui::EndCombo();
  }

  ImGui::PopItemWidth();

  if (ImGui::Button("Add Meeting")) {
    addMeetingWindowOpen = true;
  }
}
void WindowClass::drawCalendar() {
  const ImVec2 child_size = ImVec2(ImGui::GetContentRegionAvail().x, 400.0f);
  ImGui::BeginChild("##calendar", child_size, false);

  const float original_font_size = ImGui::GetFontSize();
  ImGui::SetWindowFontScale(calendarFontSize);

  const std::chrono::time_point curr_time =
      std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now());
  const auto todays_date = std::chrono::year_month_day(curr_time);

  for (std::uint32_t month = 1; month <= 12; month++) {
    ImGui::Text("%s", std::format("{:.3}", monthNames[month - 1]).data());
    ImGui::SameLine();

    for (std::uint32_t day = 1; day <= 31; day++) {
      const std::chrono::year_month_day curr_date = std::chrono::year_month_day(
          std::chrono::year(selectedYear), std::chrono::month(month),
          std::chrono::day(day));
      if (!curr_date.ok()) {
        break;
      }
      ImGui::SameLine();

      if (curr_date == todays_date) {
        ImGui::TextColored(ImVec4(0, 1.0f, 0, 1.0f), "%s",
                           std::to_string(day).data());
      } else if (curr_date == selectedDate) {
        ImGui::TextColored(ImVec4(0, 0, 1.0f, 1.0f), "%s",
                           std::to_string(day).data());
      } else if (meetings.contains(curr_date)) {
        ImGui::TextColored(ImVec4(1.0f, 0, 0, 1.0f), "%s",
                           std::to_string(day).data());
      } else {
        ImGui::Text("%s", std::to_string(day).data());
      }

      if (ImGui::IsItemClicked()) {
        selectedDate = curr_date;
        updateSelectedDateVariables();
      }
    }
  }

  ImGui::SetWindowFontScale(original_font_size);
  ImGui::EndChild();
}
void WindowClass::drawAddMeetingWindow() {
  static char meeting_name_buffer[248] = "...";

  ImGui::SetNextWindowSize(popupSize);
  ImGui::SetNextWindowPos(popupPos);

  ImGui::Begin("###addMeeting", &addMeetingWindowOpen, popupFlags);
  ImGui::Text("Add meeting to %lu.%s.%lu", selectedDay,
              monthNames[selectedMonth - 1].data(), selectedYear);
  ImGui::InputText("Meeting Name", meeting_name_buffer,
                   sizeof(meeting_name_buffer));

  if (ImGui::Button("Save")) {
    meetings[selectedDate].push_back(Meeting{meeting_name_buffer});
    std::memset(meeting_name_buffer, 0, sizeof(meeting_name_buffer));
    addMeetingWindowOpen = false;
  }
  ImGui::SameLine();
  if (ImGui::Button("Cancel")) {
    addMeetingWindowOpen = false;
  }
  ImGui::End();
}
void WindowClass::drawMeetingList() {
  if (!meetings.size()) {
    ImGui::Text("No meetings at all.");
    return;
  }

  ImGui::Text("Meetings on %lu.%s.%lu", selectedDay,
              monthNames[selectedMonth - 1].data(), selectedYear);

  if (!meetings.contains(selectedDate)) {
    ImGui::Text("No meetings for this day.");
    return;
  }
  
  if (meetings[selectedDate].empty()) {
    ImGui::Text("No meetings for this day.");
    return;
  }

  for (Meeting &meeting : meetings[selectedDate]) {
    ImGui::BulletText("%s", meeting.name.data());

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
      std::erase(meetings[selectedDate], meeting);
      if (meetings[selectedDate].empty()) {
        meetings.erase(selectedDate);
      }        
      return;
    }
  }
}

void WindowClass::loadMeetingsFromFile(std::string_view filename) {
  std::ifstream in = std::ifstream{filename.data(), std::ios::binary};

  if (!in || !in.is_open()) {
    return;
  }

  std::size_t num_meets{0};
  in.read(reinterpret_cast<char *>(&num_meets), sizeof(num_meets));

  for (std::size_t i = 0; i < num_meets; i++) {
    std::chrono::year_month_day date{};
    in.read(reinterpret_cast<char *>(&date), sizeof(date));

    std::size_t num_meetings_on_date{0};
    in.read(reinterpret_cast<char *>(&num_meetings_on_date),
            sizeof(num_meetings_on_date));
    for (std::size_t i = 0; i < num_meetings_on_date; i++) {
      Meeting meeting = Meeting::deserialize(in);
      meetings[date].push_back(meeting);
    }
  }

  in.close();
}
void WindowClass::saveMeetingsToFile(std::string_view filename) {
  std::ofstream out = std::ofstream{filename.data()};

  if (!out || !out.is_open()) {
    return;
  }

  const std::size_t meetings_count = meetings.size();
  out.write(reinterpret_cast<const char *>(&meetings_count),
            sizeof(meetings_count));

  for (const auto &[date, meeting_vec] : meetings) {
    out.write(reinterpret_cast<const char *>(&date), sizeof(date));

    const std::size_t meetings_count_on_date = meeting_vec.size();
    out.write(reinterpret_cast<const char *>(&meetings_count_on_date),
              sizeof(meetings_count_on_date));

    for (const Meeting &meeting : meeting_vec) {
      meeting.serialize(out);
    }
  }

  out.close();
}

void WindowClass::updateSelectedDateVariables() {
  selectedDay =
      static_cast<std::uint64_t>(selectedDate.day().operator unsigned int());
  selectedMonth =
      static_cast<std::uint64_t>(selectedDate.month().operator unsigned int());
  selectedYear = static_cast<std::uint64_t>(int(selectedDate.year()));
}

void WindowClass::Meeting::serialize(std::ofstream &out) const {
  const std::string::size_type name_length = name.size();
  out.write(reinterpret_cast<const char *>(&name_length), sizeof(name_length));

  out.write(name.data(), static_cast<std::streamsize>(name.size()));
}
WindowClass::Meeting WindowClass::Meeting::deserialize(std::ifstream &in) {
  Meeting meeting{};
  std::string::size_type name_length{};
  in.read(reinterpret_cast<char *>(&name_length), sizeof(name_length));
  meeting.name.resize(name_length);
  in.read(meeting.name.data(), std::streamsize(name_length));
  return meeting;
}

void render(WindowClass &window_obj) { window_obj.draw("Label"); }
