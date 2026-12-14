/**
 * @file Memory.hpp
 * @brief Declaration of the Memory class.
 *
 * @version 0.0.2
 * @date 2024-10-24
 *
 * @author Niels Wieser
 * @author Nicolai Müller
 */

#pragma once
#include <cmath>
#include <cstdint>
#include <iostream>
#include <tuple>
#include <vector>
#include <random>

#include "Util/FileParsing.hpp"
#include "boost/generator_iterator.hpp"
#include "boost/random.hpp"

namespace Hardware {     
    class MemoryNode {
    public:
        MemoryNode();
        ~MemoryNode();
        void Append(bool is_node_one);
        MemoryNode* GetNode(bool select_node_one);
        std::vector<uint64_t> data;
    private:
        MemoryNode* children[2] = {nullptr, nullptr};
    };

class CompactMemoryTree {
    public:
        CompactMemoryTree(uint64_t number_of_address_bits, uint64_t number_of_data_bits,
                          uint64_t randomness_address, uint64_t group_input_start, uint64_t group_input_end,
                          bool is_using_randomness, bool is_using_group_input);
        ~CompactMemoryTree();
        void Write(uint64_t address, std::vector<uint64_t> data);
        std::vector<uint64_t> Read(uint64_t address) const;
        uint64_t GetNumberOfAddressBits() const {
            return number_of_address_bits_;
        }
        uint64_t GetNumberOfDataBits() const {
            return number_of_data_bits_;
        }

        MemoryNode* memory_node_;
        std::vector<uint64_t> default_return_; // const?
        std::vector<uint64_t> input_values;
        boost::random::uniform_int_distribution<> distribution;
        boost::mt19937* rng_;
        

   private:
        uint64_t number_of_address_bits_;
        uint64_t number_of_data_bits_;
        uint64_t randomness_address_;
        bool     is_using_randomness_;
        bool     is_using_group_input_;
        uint64_t group_input_start_;
        uint64_t group_input_end_;
   };
   
class PortGroup {
 public:
  PortGroup(uint64_t number_of_address_bits, uint64_t number_of_data_bits,
            std::tuple<uint64_t, uint64_t, bool, bool>& group_config);

  void ReadWithEnable(uint64_t clk_value,
      const std::vector<uint64_t>::const_iterator& addr_begin,
      std::vector<uint64_t>::iterator& read_begin,
      CompactMemoryTree* cmp) const;

  void ReadWithoutEnable(uint64_t clk_value,
      const std::vector<uint64_t>::const_iterator& addr_begin,
      std::vector<uint64_t>::iterator& read_begin,
      CompactMemoryTree* cmp) const;

  void WriteWithEnable(uint64_t clk_value,
    const std::vector<uint64_t>::const_iterator& addr_begin,
    CompactMemoryTree* cmp);

  void WriteWithoutEnable(uint64_t clk_value,
      const std::vector<uint64_t>::const_iterator& addr_begin,
      CompactMemoryTree* cmp);

  bool IsWriteMode() const;
  bool IsTransparent() const;
  uint64_t GetNumberOfPorts() const;
  uint64_t GetNumberOfEnableBits() const;

 private:
  uint64_t number_of_ports_;
  uint64_t number_of_address_bits_;
  uint64_t number_of_data_bits_;
  uint64_t number_of_enable_bits_;
  bool write_mode_;
  bool transparency_;
  std::vector<uint64_t> responsible_enable_bits_per_data_bit_;
};

class Memory {
 public:
  Memory(uint64_t number_of_address_bits, uint64_t number_of_data_bits,
         std::vector<std::tuple<uint64_t, uint64_t, bool, bool>>& group_config,
         std::vector<vlog_bit_t>& initial_data_bits,
         uint64_t randomness_address, uint64_t group_input_start, uint64_t group_input_end,
         bool is_using_randomness, bool is_using_group_input);
  ~Memory();

  void Reset();
  std::vector<uint64_t> Evaluate(uint64_t clk_value, const std::vector<uint64_t>& bitsliced_inputs);
  void set_input_values(std::vector<uint64_t> input_values);
  void set_prng(boost::mt19937* rng);

 private:
  uint64_t number_of_address_bits_;
  uint64_t number_of_data_bits_;
  std::vector<vlog_bit_t> initial_data_bits_;
  std::vector<PortGroup> groups_;
  std::vector<uint64_t> bitsliced_data_to_read_;
  CompactMemoryTree* cmt_;

  void Read(uint64_t clk_value, const std::vector<uint64_t>& bitsliced_inputs,
            std::vector<uint64_t>& bitsliced_data_to_read,
            bool transparency) const;
  void Write(uint64_t clk_value, const std::vector<uint64_t>& bitsliced_inputs, bool transparency);
};
}  // namespace Hardware
