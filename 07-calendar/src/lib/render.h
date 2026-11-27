#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <imgui.h>
#include <map>
#include <string>
#include <string_view>
#include <vector>

class WindowClass {
public:
  static constexpr std::array<std::string_view, 12> monthNames =
      std::array<std::string_view, 12>{"January", "February", "March",
                                       "April",   "May",      "June",
                                       "July",    "August",   "September",
                                       "October", "November", "December"};
  static constexpr std::uint64_t minYear = 2000U;
  static constexpr std::uint64_t maxYear = 2038U;

  struct Meeting {
    std::string name;

    void serialize(std::ofstream &out) const;
    static Meeting deserialize(std::ifstream &in);

    constexpr bool operator==(const Meeting &rhs) { return name == rhs.name; }
  };

  static constexpr ImVec2 popupSize = ImVec2(300.0F, 100.0F);
  static constexpr ImVec2 popupPos = ImVec2(1280.0F / 2.0F - popupSize.x / 2.0F,
                                            720.0F / 2.0F - popupSize.y / 2.0F);
  static constexpr ImGuiWindowFlags popupFlags =
      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
      ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar;

public:
  void draw(std::string_view label);

  void drawDateCombo();
  void drawCalendar();
  void drawAddMeetingWindow();
  void drawMeetingList();

  void loadMeetingsFromFile(std::string_view filename);
  void saveMeetingsToFile(std::string_view filename);

  void updateSelectedDateVariables();

private:
  std::uint64_t selectedDay = 1;
  std::uint64_t selectedMonth = 1;
  std::uint64_t selectedYear = 2023;
  std::chrono::year_month_day selectedDate;

  bool addMeetingWindowOpen = false;

  float calendarFontSize = 1.25f;

  std::map<std::chrono::year_month_day, std::vector<Meeting>> meetings;
};

void render(WindowClass &window_obj);
