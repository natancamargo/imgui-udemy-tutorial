#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <ios>
#include <iostream>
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
  drawSizeButtons();
  ImGui::Separator();
  drawIoButtons();
  ImGui::Separator();
  drawTable();
  ImGui::End();
}

void WindowClass::saveToCSVFile(std::string_view filename) {
  std::ofstream out = std::ofstream{filename.data()};
  if (!out || !out.is_open())
    return;

  for (std::uint32_t row = 0; row < numRows; row++) {
    for (std::uint32_t col = 0; col < numCols; col++) {
      out << data[row][col];
      out << ',';
    }
    out << '\n';
  }

  out.close();
}

void WindowClass::loadFromCSVFile(std::string_view filename) {
  std::ifstream in = std::ifstream{filename.data()};
  if (!in || !in.is_open())
    return;

  data.clear();

  std::string line = std::string{};
  std::uint32_t num_rows = 0u;

  while (std::getline(in, line)) {
    std::istringstream ss{line};
    std::vector<float> row;
    std::string value{};

    while (std::getline(ss, value, ',')) {
      row.push_back(std::stof(value));
    }

    data.push_back(row);
    num_rows++;
  }

  numRows = num_rows;
  if (numRows > 0u) {
    numCols = static_cast<std::uint32_t>(data[0].size());
  } else {
    numCols = 0;
  }

  in.close();
}

void WindowClass::drawSavePopup() {
  const bool esc_pressed = ImGui::IsKeyPressed(ImGuiKey_Escape);

  static char saveFileNameBuffer[256];
  std::memcpy(saveFileNameBuffer, filenameBuffer, sizeof(saveFileNameBuffer));

  setPopupLayout();
  if (ImGui::BeginPopupModal("Save File", nullptr, popupFlags)) {

    ImGui::InputText("Filename", saveFileNameBuffer,
                     sizeof(saveFileNameBuffer));

    if (ImGui::Button("Save", popupButtonSize)) {
      saveToCSVFile(filenameBuffer);
      ImGui::CloseCurrentPopup();
    }

    ImGui::SameLine();

    if (ImGui::Button("Cancel", popupButtonSize) || esc_pressed) {
      ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
  }
}

void WindowClass::drawLoadPopup() {
  const bool esc_pressed = ImGui::IsKeyPressed(ImGuiKey_Escape);

  static char readFileNameBuffer[256];
  std::memcpy(readFileNameBuffer, filenameBuffer, sizeof(readFileNameBuffer));

  setPopupLayout();
  if (ImGui::BeginPopupModal("Load File", nullptr, popupFlags)) {

    ImGui::InputText("Filename", readFileNameBuffer,
                     sizeof(readFileNameBuffer));

    if (ImGui::Button("Read", popupButtonSize)) {
      loadFromCSVFile(filenameBuffer);
      ImGui::CloseCurrentPopup();
    }

    ImGui::SameLine();

    if (ImGui::Button("Cancel", popupButtonSize) || esc_pressed) {
      ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
  }
}

void WindowClass::drawSizeButtons() {
  bool user_added_rows = false;
  bool user_dropped_rows = false;
  bool user_added_cols = false;
  bool user_dropped_cols = false;

  int slider_value_rows = numRows;
  int slider_value_cols = numCols;

  ImGui::Text("Num Rows:");
  ImGui::SameLine();
  if (ImGui::SliderInt("##numRows", &slider_value_rows, 0, maxNumRows)) {
    user_added_rows = slider_value_rows > numRows ? true : false;
    user_dropped_rows = !user_added_rows;
    numRows = slider_value_rows;
  }
  ImGui::SameLine();
  if (ImGui::Button("Add Row") && numRows < maxNumRows) {
    numRows++;
    user_added_rows = true;
  }
  ImGui::SameLine();
  if (ImGui::Button("Drop Row") && numRows > 0) {
    numRows--;
    user_dropped_rows = true;
  }

  ImGui::Text("Num Cols:");
  ImGui::SameLine();
  if (ImGui::SliderInt("##numCols", static_cast<int *>(&slider_value_cols), 0,
                       maxNumCols)) {
    user_added_cols = slider_value_cols > numCols ? true : false;
    user_dropped_cols = !user_added_cols;
    numCols = slider_value_cols;
  }
  ImGui::SameLine();
  if (ImGui::Button("Add Col") && numCols < maxNumCols) {
    numCols++;
    user_added_cols = true;
  }
  ImGui::SameLine();
  if (ImGui::Button("Drop Col") && numCols > 0) {
    numCols--;
    user_dropped_cols = true;
  }

  const std::uint32_t num_rows_i32 = static_cast<std::uint32_t>(data.size());
  if (user_added_rows) {
    for (std::uint32_t row = num_rows_i32; row < numRows; row++) {
      data.push_back(std::vector<float>(numCols, 0.0F));
    }
  } else if (user_added_cols) {
    for (std::uint32_t row = 0; row < numRows; row++) {
      const std::uint32_t num_cols_i32 =
          static_cast<std::int32_t>(data[row].size());
      for (std::uint32_t col = num_cols_i32; col < numCols; col++) {
        data[row].push_back(0.0F);
      }
    }
  } else if (user_dropped_rows) {
    for (std::uint32_t row = num_rows_i32; row > numRows; row--) {
      data.push_back(std::vector<float>(numCols, 0.0F));
    }
  } else if (user_dropped_cols) {
    for (std::uint32_t row = 0; row < numRows; row++) {
      const std::uint32_t num_cols_i32 =
          static_cast<std::int32_t>(data[row].size());
      for (std::uint32_t col = num_cols_i32; col > numCols; col--) {
        data[row].push_back(0.0F);
      }
    }
  }
}
void WindowClass::drawIoButtons() {
  if (ImGui::Button("Save")) {
    ImGui::OpenPopup("Save File");
  }
  ImGui::SameLine();
  if (ImGui::Button("Load")) {
    ImGui::OpenPopup("Load File");
  }
  ImGui::SameLine();
  if (ImGui::Button("Clear")) {
    data.clear();
    numRows = 0;
    numCols = 0;
  }
  drawSavePopup();
  drawLoadPopup();
}
void WindowClass::drawTable() {
  constexpr ImGuiTableFlags table_flas =
      ImGuiTableFlags_BordersV | ImGuiTableFlags_BordersOuter;

  static int row_clicked = 0;
  static int col_clicked = 0;

  if (numCols == 0) {
    return;
  }

  ImGui::BeginTable("Table", numCols, table_flas);

  for (std::uint32_t col = 0; col < numCols; col++) {
    std::string col_name = std::format("{}", 'A' + col);
    ImGui::TableSetupColumn(col_name.data(), ImGuiTableColumnFlags_WidthFixed,
                            800.0F / static_cast<float>(numCols));
  }

  ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
  for (std::uint32_t col = 0; col < numCols; col++) {
    plotCellValue("%c", 'A'+col);
  }

  for (std::uint32_t row = 0; row < numRows; row++) {
    for (std::uint32_t col = 0; col < numCols; col++) {
      plotCellValue("%f", data[row][col]);

      if (ImGui::IsItemClicked()) {
        ImGui::OpenPopup("Change Value");
        row_clicked = row;
        col_clicked = col;
      }

      if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Cell: (%d, %d)", row, col);
      }        
    }
    ImGui::TableNextRow();
  }

  drawValuePopup(row_clicked, col_clicked);
  
  ImGui::EndTable();
}

void WindowClass::drawValuePopup(const int row, const int col) {
  static char buffer[64] = {'\0'};
  
  const bool esc_pressed = ImGui::IsKeyPressed(ImGuiKey_Escape);
  
  setPopupLayout();
  if (ImGui::BeginPopupModal("Change Value", nullptr, popupFlags)) {

    std::string label = std::format("##{}_{}", row, col);
    ImGui::InputText(label.data(), buffer, sizeof(filenameBuffer));

    if (ImGui::Button("Update", popupButtonSize)) {
      data[row][col] = std::stof(buffer);

      ImGui::CloseCurrentPopup();
    }

    if (ImGui::Button("Cancel", popupButtonSize) || esc_pressed) {
      ImGui::CloseCurrentPopup();
    }
    
    ImGui::EndPopup();
  }
}

template <typename T>
void WindowClass::plotCellValue(std::string_view formatter, const T value) {
  ImGui::TableNextColumn();
  ImGui::Text(formatter.data(), value);
}
void WindowClass::setPopupLayout() {
  ImGui::SetNextWindowSize(popupSize);
  ImGui::SetNextWindowPos(popupPos);
}

void render(WindowClass &window_obj) { window_obj.draw("Label"); }
