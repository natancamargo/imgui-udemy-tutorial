#pragma once

#include <cstdint>
#include <imgui.h>
#include <string>
#include <string_view>
#include <vector>

class WindowClass {
public:
  static constexpr ImVec2 popupSize = ImVec2(300.0F, 100.0F);
  static constexpr ImVec2 popupPos = ImVec2(1280.0F / 2.0F - popupSize.x / 2.0F,
                                            720.0F / 2.0F - popupSize.y / 2.0F);
  static constexpr ImGuiWindowFlags popupFlags =
      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
      ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar;
  static constexpr ImVec2 popupButtonSize = ImVec2(120.0F, 0.0F);

  static constexpr std::uint32_t maxNumRows = 30;
  static constexpr std::uint32_t maxNumCols = 8;
public:
  void draw(std::string_view label);
  void drawMenu();

  void drawSavePopup();
  void drawLoadPopup();

  void saveToCSVFile(std::string_view filename);
  void loadFromCSVFile(std::string_view filename);

  void drawSizeButtons();
  void drawIoButtons();
  void drawTable();

  void drawValuePopup(const int row, const int col);

  template <typename T>
  void plotCellValue(std::string_view formatter, const T value);
  void setPopupLayout();

  bool quit = false;
private:
  char filenameBuffer[256] = "test.csv";

  std::uint32_t numCols = 0;
  std::uint32_t numRows = 0;
  std::vector<std::vector<float>> data{};  
};

void render(WindowClass &window_obj);
