#include <iostream>
#include <sstream>
#include <string>
#include <optional>

#include "convert.hpp"   // 你已有: AbcReadNetworkOrThrow / AbcToMockAig / MockAigToAbcNtk
#include "mockopt.hpp"   // 你已有: mock_optimize_xmg(...) 或类似接口

enum class NetKind { NONE, ABC, MOCK };

int main() {
  pabc::Abc_Ntk_t* cur_abc = nullptr;
  std::optional<MockAigWithNames> cur_mock;
  NetKind current = NetKind::NONE;

  auto clear_abc = [&]() {
    if (cur_abc) {
      pabc::Abc_NtkDelete(cur_abc);
      cur_abc = nullptr;
    }
  };

  std::string line;
  while (true) {
    std::cout << "mock_abc> ";
    if (!std::getline(std::cin, line)) break;
    if (line.empty()) continue;

    std::istringstream iss(line);
    std::string cmd;
    iss >> cmd;

    try {
      if (cmd == "quit" || cmd == "exit") {
        break;
      } else if (cmd == "read_by_abc") {
        std::string file; iss >> file;
        if (file.empty()) { std::cout << "usage: read_by_abc <file>\n"; continue; }

        clear_abc();
        cur_abc = AbcReadNetworkOrThrow(file, true);
        cur_mock.reset();
        current = NetKind::ABC;
        std::cout << "[ok] read_by_abc\n";

      } else if (cmd == "read_by_mock") {
        std::string file; iss >> file;
        if (file.empty()) { std::cout << "usage: read_by_mock <file>\n"; continue; }

        clear_abc();
        cur_abc = AbcReadNetworkOrThrow(file, true);
        cur_mock = AbcToMockAig(cur_abc);
        current = NetKind::MOCK;
        std::cout << "[ok] read_by_mock\n";

      } else if (cmd == "convert") {
        std::string dir; iss >> dir;
        if (dir == "abc_to_mock") {
          if (current != NetKind::ABC || !cur_abc) {
            std::cout << "[err] no ABC network loaded\n"; continue;
          }
          cur_mock = AbcToMockAig(cur_abc);
          current = NetKind::MOCK;
          std::cout << "[ok] convert abc_to_mock\n";

        } else if (dir == "mock_to_abc") {
          if (current != NetKind::MOCK || !cur_mock.has_value()) {
            std::cout << "[err] no MOCK network loaded\n"; continue;
          }
          pabc::Abc_Ntk_t* n = MockAigToAbcNtk(cur_mock->aig, cur_mock->pi_names, cur_mock->po_names);
          if (!n) throw std::runtime_error("MockAigToAbcNtk failed");
          clear_abc();
          cur_abc = n;
          current = NetKind::ABC;
          std::cout << "[ok] convert mock_to_abc\n";
        } else {
          std::cout << "usage: convert <abc_to_mock|mock_to_abc>\n";
        }

      } else if (cmd == "mockopt") {
        if (current != NetKind::MOCK || !cur_mock.has_value()) {
          std::cout << "[err] no MOCK network loaded\n"; continue;
        }
        cur_mock->aig = mock_optimize_xmg(cur_mock->aig); // 用你现有接口名替换
        std::cout << "[ok] mockopt\n";

      } else if (cmd == "ps") {
        if (current == NetKind::ABC && cur_abc) {
          std::cout << "[ABC] PI=" << pabc::Abc_NtkPiNum(cur_abc)
                    << " PO=" << pabc::Abc_NtkPoNum(cur_abc)
                    << " NODE=" << pabc::Abc_NtkNodeNum(cur_abc) << "\n";
        } else if (current == NetKind::MOCK && cur_mock.has_value()) {
          std::cout << "[MOCK-AIG] PI=" << cur_mock->aig.num_pis()
                    << " PO=" << cur_mock->aig.num_pos()
                    << " GATE=" << cur_mock->aig.num_gates() << "\n";
        } else {
          std::cout << "[NONE] no network loaded\n";
        }

      } else {
        std::cout << "unknown command\n";
      }
    } catch (const std::exception& e) {
      std::cout << "[exception] " << e.what() << "\n";
    }
  }

  if (cur_abc) pabc::Abc_NtkDelete(cur_abc);
  return 0;
}