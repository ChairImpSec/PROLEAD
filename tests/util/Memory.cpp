#include "Hardware/Memory.hpp"

#include <catch2/catch.hpp>

namespace Hardware {
TEST_CASE("Test the Memory class", "[Memory]") {
  std::vector<uint64_t> bitsliced_inputs;
  std::vector<uint64_t> expected_output;

  SECTION("Set and read init string") {
    std::vector<vlog_bit_t> initial_data_bits(16);
    std::vector<std::tuple<uint64_t, uint64_t, bool, bool>> group_config;
    group_config.emplace_back(std::make_tuple(1, 1, false, false));

    initial_data_bits = {vlog_bit_t::one,  vlog_bit_t::zero,
                         vlog_bit_t::zero, vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::zero,
                         vlog_bit_t::zero, vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::one};

    Memory memory(1, 8, group_config, initial_data_bits, 0, 0, 0, false, false);

    bitsliced_inputs = {0, UINT64_MAX};  //Addr, EN
    expected_output = {UINT64_MAX, 0, 0, UINT64_MAX,
      UINT64_MAX, 0, 0, UINT64_MAX};
    std::vector<uint64_t> output = memory.Evaluate(UINT64_MAX, bitsliced_inputs);
    if (output.size() != expected_output.size())
      throw std::runtime_error("Array size does not match!");
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);


    bitsliced_inputs = {UINT64_MAX, UINT64_MAX};
    expected_output = {UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX,
      UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);
  }

  SECTION("Set and read init string with multiple bit addresses") {
    std::vector<vlog_bit_t> initial_data_bits(28);
    std::vector<std::tuple<uint64_t, uint64_t, bool, bool>> group_config;
    group_config.emplace_back(std::make_tuple(1, 1, false, false));

    initial_data_bits = {vlog_bit_t::one,  vlog_bit_t::zero,
                         vlog_bit_t::zero, vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::zero,
                         vlog_bit_t::zero, vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::zero,
                         vlog_bit_t::zero, vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::zero,
                         vlog_bit_t::one,  vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::one,
                         vlog_bit_t::one,  vlog_bit_t::one};
    Memory memory(2, 7, group_config, initial_data_bits, 0, 0, 0, false, false);

    bitsliced_inputs = {0, 0, UINT64_MAX};
    expected_output = {0, 0, UINT64_MAX, UINT64_MAX, 0, 0, UINT64_MAX};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {0, UINT64_MAX, UINT64_MAX};
    expected_output = {0, UINT64_MAX, UINT64_MAX, 0, 0, UINT64_MAX, UINT64_MAX};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);
    
    bitsliced_inputs = {UINT64_MAX, 0, UINT64_MAX};
    expected_output = {UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX,
      UINT64_MAX, UINT64_MAX, UINT64_MAX};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);
    
    bitsliced_inputs = {UINT64_MAX, UINT64_MAX, UINT64_MAX};
    expected_output = {UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX,
      UINT64_MAX, UINT64_MAX, UINT64_MAX};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);
  }

  SECTION("Write data and read it back in transparent mode") {
    std::vector<vlog_bit_t> initial_data_bits(16, vlog_bit_t::zero);
    std::vector<std::tuple<uint64_t, uint64_t, bool, bool>> group_config;
    group_config.emplace_back(std::make_tuple(1, 1, true, true));
    group_config.emplace_back(std::make_tuple(1, 1, false, true));
    Memory memory(1, 8, group_config, initial_data_bits, 0, 0, 0, false, false);

    uint64_t msbs = UINT64_MAX << 32;
    uint64_t lsbs = UINT64_MAX >> 32;
    uint64_t all = UINT64_MAX;

    bitsliced_inputs = {0,    msbs, msbs, msbs, msbs, msbs,
                        msbs, msbs, msbs, all,  0,    all};
    expected_output = {msbs, msbs, msbs, msbs, msbs, msbs, msbs, msbs};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {0,    lsbs, lsbs, lsbs, lsbs, lsbs,
                        lsbs, lsbs, lsbs, all,  0,    all};
    expected_output = {lsbs, lsbs, lsbs, lsbs, lsbs, lsbs, lsbs, lsbs};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {0,    msbs, msbs, msbs, msbs, msbs,
                        msbs, msbs, msbs, msbs, 0,    all};
    expected_output = {all, all, all, all, all, all, all, all};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {all, all, all, all, all, all,
                        all, all, all, 0,   all, all};
    expected_output = {0, 0, 0, 0, 0, 0, 0, 0};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {all, all, all, all, all, all,
                        all, all, all, all, all, 0};
    expected_output = {0, 0, 0, 0, 0, 0, 0, 0};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {all, all, all, all, all, all,
                        all, all, all, all, all, all};
    expected_output = {all, all, all, all, all, all, all, all};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {all,  lsbs, lsbs, lsbs, lsbs, lsbs,
                        lsbs, lsbs, lsbs, all,  all,  lsbs};
    expected_output = {all, all, all, all, all, all, all, all};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);
  }

  SECTION("Write data and read it back in non-transparent mode") {
    std::vector<vlog_bit_t> initial_data_bits(16, vlog_bit_t::zero);
    std::vector<std::tuple<uint64_t, uint64_t, bool, bool>> group_config;
    group_config.emplace_back(std::make_tuple(1, 1, true, false));
    group_config.emplace_back(std::make_tuple(1, 1, false, false));
    Memory memory(1, 8, group_config, initial_data_bits, 0, 0, 0, false, false);

    uint64_t msbs = UINT64_MAX << 32;
    uint64_t lsbs = UINT64_MAX >> 32;
    uint64_t all = UINT64_MAX;

    bitsliced_inputs = {0,    msbs, msbs, msbs, msbs, msbs,
                        msbs, msbs, msbs, all,  0,    all};
    expected_output = {0, 0, 0, 0, 0, 0, 0, 0};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {0,    lsbs, lsbs, lsbs, lsbs, lsbs,
                        lsbs, lsbs, lsbs, all,  0,    all};
    expected_output = {msbs, msbs, msbs, msbs, msbs, msbs, msbs, msbs};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {0,    msbs, msbs, msbs, msbs, msbs,
                        msbs, msbs, msbs, msbs, 0,    all};
    expected_output = {lsbs, lsbs, lsbs, lsbs, lsbs, lsbs, lsbs, lsbs};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {all, all, all, all, all, all,
                        all, all, all, 0,   all, all};
    expected_output = {0, 0, 0, 0, 0, 0, 0, 0};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {all, all, all, all, all, all,
                        all, all, all, all, all, 0};
    expected_output = {0, 0, 0, 0, 0, 0, 0, 0};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {all, all, all, all, all, all,
                        all, all, all, all, all, all};
    expected_output = {all, all, all, all, all, all, all, all};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {all,  lsbs, lsbs, lsbs, lsbs, lsbs,
                        lsbs, lsbs, lsbs, all,  all,  lsbs};
    expected_output = {all, all, all, all, all, all, all, all};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);
  }

  SECTION(
      "Write data and read it back with more than one byte in transparent "
      "mode") {
    std::vector<vlog_bit_t> initial_data_bits(32, vlog_bit_t::zero);
    std::vector<std::tuple<uint64_t, uint64_t, bool, bool>> group_config;
    group_config.emplace_back(std::make_tuple(1, 2, true, true));
    group_config.emplace_back(std::make_tuple(1, 2, false, true));
    Memory memory(1, 16, group_config, initial_data_bits, 0, 0, 0, false, false);

    bitsliced_inputs = {// Port 0
                        UINT64_MAX,  // Address Write Port
                        UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX, 0, UINT64_MAX, UINT64_MAX, // Data byte 0
                        0, 0, 0, 0, 0, 0, 0, 0, // Data byte 1
                        UINT64_MAX, 0, // Enable bits
                        // Port 1
                        UINT64_MAX,  // Address Read Port 
                        UINT64_MAX, 0}; // Enable bits};
    expected_output  = {// Port 0
                        UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX, 0, UINT64_MAX, UINT64_MAX, // Data byte 0
                        0, 0, 0, 0, 0, 0, 0, 0}; // Data byte 1
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);
  }

  SECTION("Test init string with parse grammar") {
    std::vector<std::tuple<uint64_t, uint64_t, bool, bool>> group_config;
    group_config.emplace_back(std::make_tuple(1, 1, false, false));

    VlogConstGrammar grammar;
    std::string init_string("8'hD6");
    std::vector<vlog_bit_t> initial_data_bits = grammar.Parse(init_string);
    Memory memory(1, 4, group_config, initial_data_bits, 0, 0, 0, false, false);

    bitsliced_inputs = {0, UINT64_MAX};
    expected_output  = {0, UINT64_MAX, UINT64_MAX, 0};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {UINT64_MAX, UINT64_MAX};
    expected_output  = {UINT64_MAX, UINT64_MAX, 0, UINT64_MAX};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);
  }

  SECTION("Test init string with parse grammar, without enable") {
    std::vector<std::tuple<uint64_t, uint64_t, bool, bool>> group_config;
    group_config.emplace_back(std::make_tuple(1, 0, false, false));

    VlogConstGrammar grammar;
    std::string init_string("8'hD6");
    std::vector<vlog_bit_t> initial_data_bits = grammar.Parse(init_string);
    Memory memory(1, 4, group_config, initial_data_bits, 0, 0, 0, false, false);

    bitsliced_inputs = {0};
    expected_output  = {0, UINT64_MAX, UINT64_MAX, 0};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);

    bitsliced_inputs = {UINT64_MAX};
    expected_output  = {UINT64_MAX, UINT64_MAX, 0, UINT64_MAX};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);
  }

  SECTION("Test init string with parse grammar") {
    std::vector<std::tuple<uint64_t, uint64_t, bool, bool>> group_config;
    group_config.emplace_back(std::make_tuple(1, 1, false, false));
  
    VlogConstGrammar grammar;
    std::string init_string("8192'h6f6c6300657079742d756d6d006173692c7663736972007375746174730067657200657079745f6563697665640079636e6575716572662d65736162656d6974006c65646f6d00656c62697461706d6f6300736c6c65632d657a69732300736c6c65632d737365726464612309000000020000000200000050c3000069000000040000000300000003000000c200000004000000030000000800000000000000000000c0000000004b000000100000000300000000000000613035353631736e1b00000009000000030000000000003030303030303063407472617501000000020000000200000000000c000000000000000002000000004b000000100000000300000007000000010000000300000001000000ae00000010000000030000000000000030746e696c632c76637369721b0000000d000000030000000000003030303030303240746e696c6301000000a70000000000000003000000000000007375622d656c706d697300636f732d657261622d656b6970732c7261626263751b0000002100000003000000020000000f00000004000000030000000200000000000000040000000300000000636f730100000002000000000000100000000000000080000000004b0000001000000003000000000079726f6d656d3f00000007000000030000000030303030303030384079726f6d656d01000000020000000200000002000000010000009f0000000400000003000000000063746e692d7570632c76637369721b0000000f000000030000008a0000000000000003000000010000007900000004000000030000000000000072656c6c6f72746e6f632d747075727265746e690100000050c300006900000004000000030000000000323376732c7663736972600000000b000000030000000000007375616d6932337672560000000a0000000300000000000076637369721b00000006000000030000000000000079616b6f4f0000000500000003000000000000004b0000000400000003000000007570633f000000040000000300000000000030407570630100000050c300002c0000000400000003000000000000000f000000040000000300000001000000000000000400000003000000000000007375706301000000000000657261622d656b6970732c7261626263752600000012000000030000000000007665642d657261622d656b6970732c7261626263751b0000001600000003000000020000000f0000000400000003000000020000000000000004000000030000000000000001000000000000000000000000000000000000003c030000cc00000000000000100000001100000028000000740300003800000040040000edfe0dd0000000008000000000000000000280670182a283f14025730202859300000297");
    std::vector<vlog_bit_t> initial_data_bits = grammar.Parse(init_string);
    Memory memory(8, 32, group_config, initial_data_bits, 0, 0, 0, false, false);
  
    bitsliced_inputs = {0, 0, 0, 0, 0, 0, 0, 0, UINT64_MAX};
    expected_output  = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, UINT64_MAX, 0, UINT64_MAX, 0, 0, UINT64_MAX, 0, UINT64_MAX, UINT64_MAX, UINT64_MAX};
    REQUIRE(memory.Evaluate(UINT64_MAX, bitsliced_inputs) == expected_output);
  }
}
}  // namespace Hardware
