#include "Hardware/SharedData.hpp"

SharedData::SharedData(const CircuitStruct& circuit, const Settings& settings)
    : one_in_64_(64),
      zero_in_64_(64),
      signal_values_(circuit.NumberOfSignals),
      register_values_(circuit.NumberOfRegValues),
      ram_values_(circuit.NumberOfRamValues),
      group_values_(settings.GetNumberOfGroups(),
        std::vector<uint64_t>(settings.GetNumberOfBitsPerGroup(), 0)) {
  uint64_t cycle_index, input_index, value_index, bitmask = 1;
  std::string signal_name;

  for (uint64_t index = 0; index < 64; ++index) {
    one_in_64_[index] = bitmask;
    zero_in_64_[index] = ~bitmask;
    bitmask <<= 1;
  }

  signal_values_[1] = 0xffffffffffffffff;
  signal_values_[3] = 0xffffffffffffffff;

  uint64_t size_of_input_element_in_bits =
      std::ceil(std::log2l(settings.input_finite_field.base)) *
      settings.input_finite_field.exponent;
  uint64_t number_of_clock_cycles = settings.GetCyclesForInputSequence();
  uint64_t number_of_assignments, input_sequence_size;

  input_sequence_.resize(number_of_clock_cycles);

  for (cycle_index = 0; cycle_index < number_of_clock_cycles; ++cycle_index) {
    for (const InputAssignment& input_assignment :
         settings.GetInputSequenceOfOneCycle(cycle_index)) {
      if (input_assignment.signal_values_.empty()) {
        if ((input_assignment.signal_names_.size() %
             size_of_input_element_in_bits) != 0) {
          throw std::invalid_argument(
              "Error while setting the input sequence. Invalid assignment "
              "length!");
        } else {
          number_of_assignments = input_assignment.signal_names_.size() /
                                  size_of_input_element_in_bits;
          input_sequence_size = input_sequence_[cycle_index].size();
          input_sequence_[cycle_index].resize(input_sequence_size +
                                              number_of_assignments);

          for (value_index = 0; value_index < number_of_assignments;
               ++value_index) {
            input_sequence_[cycle_index][input_sequence_size + value_index]
                .is_inverted_ = input_assignment.is_inverted_;
            input_sequence_[cycle_index][input_sequence_size + value_index]
                .signal_names_.resize(size_of_input_element_in_bits);
            input_sequence_[cycle_index][input_sequence_size + value_index]
                .group_indices_.resize(size_of_input_element_in_bits);
            std::copy(
                input_assignment.signal_names_.begin() +
                    value_index * size_of_input_element_in_bits,
                input_assignment.signal_names_.begin() +
                    (value_index + 1) * size_of_input_element_in_bits,
                input_sequence_[cycle_index][input_sequence_size + value_index]
                    .signal_names_.begin());
            std::copy(
                input_assignment.group_indices_.begin() +
                    value_index * size_of_input_element_in_bits,
                input_assignment.group_indices_.begin() +
                    (value_index + 1) * size_of_input_element_in_bits,
                input_sequence_[cycle_index][input_sequence_size + value_index]
                    .group_indices_.begin());
            input_sequence_[cycle_index][input_sequence_size + value_index]
                .share_index_ = input_assignment.share_index_;
            input_sequence_[cycle_index][input_sequence_size + value_index]
                .signal_indices_.resize(size_of_input_element_in_bits);
          }
        }
      } else {
        input_sequence_[cycle_index].push_back(input_assignment);
        input_sequence_[cycle_index].back().signal_indices_.resize(
            input_assignment.signal_names_.size());
      }
    }
  }

  for (cycle_index = 0; cycle_index < number_of_clock_cycles; ++cycle_index) {
    for (InputAssignment& input_assignment : input_sequence_[cycle_index]) {
      for (value_index = 0; value_index < input_assignment.signal_names_.size();
           ++value_index) {
        for (input_index = 0; input_index < (uint64_t)circuit.NumberOfSignals;
             ++input_index) {
          signal_name = circuit.signals_[input_index].Name;

          if (signal_name == input_assignment.signal_names_[value_index]) {
            input_assignment.signal_indices_[value_index] = input_index;
            break;
          }
        }
      }
    }
  }

  std::vector<uint64_t> group_values(size_of_input_element_in_bits);
  for (cycle_index = 0; cycle_index < number_of_clock_cycles; ++cycle_index) {
    for (const InputAssignment& input_assignment :
         input_sequence_[cycle_index]) {
      if (!input_assignment.group_indices_.empty()) {
        if ((selected_group_values.find(input_assignment.group_indices_) ==
             selected_group_values.end()) ||
            (selected_group_values[input_assignment.group_indices_].size() <
             input_assignment.share_index_ + 1)) {
          selected_group_values[input_assignment.group_indices_].resize(
              input_assignment.share_index_ + 1,
              std::vector<uint64_t>(input_assignment.group_indices_.size(), 0));
        }
      }
    }
  }

  std::vector<std::tuple<uint64_t, uint64_t, bool, bool>> group_config;
  std::vector<vlog_bit_t> initial_data_bits;
  uint64_t number_of_address_bits, number_of_data_bits, randomness_address, group_input_start, group_input_end;
  bool is_using_randomness, is_using_group_input;
  const Cell* ram_type;

  for (std::size_t memory_index = 0;memory_index<circuit.rams_.size();++memory_index) {
		int ram_index = circuit.rams_[memory_index];
    ram_type = circuit.cells_[ram_index].type;
    number_of_address_bits = ram_type->GetRamFields()->GetNumberOfAddressBits();
    number_of_data_bits = ram_type->GetRamFields()->GetNumberOfDataBits();
    group_config = ram_type->GetRamFields()->GetGroupConfig();
    randomness_address = ram_type->GetRamFields()->GetRandomnessAddress();
    group_input_start = ram_type->GetRamFields()->GetGroupInputStart();
    group_input_end = ram_type->GetRamFields()->GetGroupInputEnd();
    is_using_randomness = ram_type->GetRamFields()->IsUsingRandomness();
    is_using_group_input = ram_type->GetRamFields()->IsUsingGroupInput();
    initial_data_bits.resize(1 << number_of_address_bits, vlog_bit_t::zero);
    for (const std::pair<std::string, std::vector<vlog_bit_t>> &p : circuit.cells_[ram_index].original_params_)
    {
      if (p.first == "INIT")
        initial_data_bits = p.second;
    }    
    memories_.emplace_back(number_of_address_bits, number_of_data_bits, group_config, initial_data_bits, randomness_address, group_input_start, group_input_end, is_using_randomness, is_using_group_input);
  }
}
