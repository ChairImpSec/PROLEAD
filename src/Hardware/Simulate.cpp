#include "Hardware/Simulate.hpp"

#include <map>
#include <unordered_set>

Simulation::Simulation(CircuitStruct& circuit, Settings& settings) {
  uint64_t index, signal_index, signal_value;
  std::string fresh_mask_signal_names;

  number_of_clock_cycles_ = settings.GetNumberOfClockCycles();
  if ((settings.GetEndConditionClockCycles()) &&
      ((settings.GetEndConditionClockCycles() + 1 +
        settings.GetNumberOfWaitCycles()) <
       settings.GetEndConditionClockCycles()))
    number_of_clock_cycles_ = settings.GetEndConditionClockCycles() + 1 +
                              settings.GetNumberOfWaitCycles();

  number_of_processed_simulations = 0;
  selected_groups_.resize(settings.GetNumberOfSimulationsPerStep());

  clock_signal_index_ =
      circuit.GetSignalIndexByName(settings.GetClockSignalName());

  always_random_inputs_rising_edge_indices_.resize(
      settings.GetNumberOfAlwaysRandomInputSignalsRisingEdge());
  for (index = 0;
       index < settings.GetNumberOfAlwaysRandomInputSignalsRisingEdge();
       ++index) {
    fresh_mask_signal_names += "{";
    for (const std::string& signal_name :
         settings.GetAlwaysRandomInputRisingEdgeElement(index)) {
      signal_index = circuit.GetSignalIndexByName(signal_name);
      always_random_inputs_rising_edge_indices_[index].push_back(signal_index);
      fresh_mask_signal_names += signal_name + ", ";
    }

    if (fresh_mask_signal_names.length() > 2) {
      fresh_mask_signal_names.erase(fresh_mask_signal_names.length() - 2);
    }

    fresh_mask_signal_names += "}, ";
  }

  if (fresh_mask_signal_names.length() > 2) {
    fresh_mask_signal_names.erase(fresh_mask_signal_names.length() - 2);
    std::cout << "Successfully matched "
              << always_random_inputs_rising_edge_indices_.size()
              << " fresh mask signals (for rising edge) ["
              << fresh_mask_signal_names << "]." << std::endl;
  }

  fresh_mask_signal_names.clear();

  always_random_inputs_falling_edge_indices_.resize(
      settings.GetNumberOfAlwaysRandomInputSignalsFallingEdge());
  for (index = 0;
       index < settings.GetNumberOfAlwaysRandomInputSignalsFallingEdge();
       ++index) {
    fresh_mask_signal_names += "{";
    for (const std::string& signal_name :
         settings.GetAlwaysRandomInputFallingEdgeElement(index)) {
      signal_index = circuit.GetSignalIndexByName(signal_name);
      always_random_inputs_falling_edge_indices_[index].push_back(signal_index);
      fresh_mask_signal_names += signal_name + ", ";
    }

    if (fresh_mask_signal_names.length() > 2) {
      fresh_mask_signal_names.erase(fresh_mask_signal_names.length() - 2);
    }

    fresh_mask_signal_names += "}, ";
  }

  if (fresh_mask_signal_names.length() > 2) {
    fresh_mask_signal_names.erase(fresh_mask_signal_names.length() - 2);
    std::cout << "Successfully matched "
              << always_random_inputs_falling_edge_indices_.size()
              << " fresh mask signals (for falling edge) ["
              << fresh_mask_signal_names << "]." << std::endl;
  }

  for (const std::pair<std::string, bool>& end_condition_signal :
       settings.GetEndConditionSignalValuePairs()) {
    signal_index = circuit.GetSignalIndexByName(end_condition_signal.first);
    signal_value =
        end_condition_signal.second ? 0xffffffffffffffff : 0x0000000000000000;
    end_condition_signals_.emplace_back(signal_index, signal_value);
  }

  for (const std::pair<std::string, bool>& fault_detection_flag :
       settings.GetFaultDetectionSignalValuePairs()) {
    signal_index = circuit.GetSignalIndexByName(fault_detection_flag.first);
    signal_value =
        fault_detection_flag.second ? 0xffffffffffffffff : 0x0000000000000000;
    fault_detection_flags_.emplace_back(signal_index, signal_value);
  }

  output_share_signal_indices_.resize(settings.GetNumberOfOutputShares());

  uint64_t number_of_values, number_of_bits;

  for (uint64_t share_index = 0;
       share_index < settings.GetNumberOfOutputShares(); ++share_index) {
    number_of_bits = std::ceil(std::log2l(settings.output_finite_field.base)) *
                     settings.output_finite_field.exponent;
    number_of_values =
        settings.GetNumberOfBitsPerOutputShare() / number_of_bits;
    output_share_signal_indices_[share_index].resize(number_of_values);

    for (uint64_t value_index = 0; value_index < number_of_values;
         ++value_index) {
      for (uint64_t bit_index = 0; bit_index < number_of_bits; ++bit_index) {
        output_share_signal_indices_[share_index][value_index].push_back(
            circuit.GetSignalIndexByName(settings.GetOutputShareName(
                share_index, value_index * number_of_bits + bit_index)));
      }
    }
  }

  if (settings.GetNumberOfExpectedOutputs() != 0 &&
      settings.GetNumberOfOutputShares() != 0) {
    expected_unshared_output_values_.resize(settings.GetNumberOfGroups());
    for (uint64_t share_index = 0; share_index < settings.GetNumberOfGroups();
         ++share_index) {
      number_of_bits =
          std::ceil(std::log2l(settings.output_finite_field.base)) *
          settings.output_finite_field.exponent;
      number_of_values =
          settings.GetNumberOfBitsPerOutputShare() / number_of_bits;
      expected_unshared_output_values_[share_index].resize(number_of_values);

      for (uint64_t value_index = 0; value_index < number_of_values;
           ++value_index) {
        for (uint64_t bit_index = 0; bit_index < number_of_bits; ++bit_index) {
          expected_unshared_output_values_[share_index][value_index].push_back(
              settings.GetExpectedOutputBit(
                  share_index, value_index * number_of_bits + bit_index));
        }
      }
    }
  }

 if (settings.IsWaveformSimulation()) {
    root_to_id_.resize(circuit.NumberOfSignals, "");
    clock_root_index_ = clock_signal_index_;

    static constexpr char FIRST = 65;
    static constexpr char LAST  = 90;
    std::string id(1, FIRST);

    auto increment_id = [&]() {
      bool carry = true;
      for (int64_t k = (int64_t)id.size() - 1; k >= 0; --k) {
        if (id[k] < LAST) { id[k]++; carry = false; break; }
        else               { id[k] = FIRST; }
      }
      if (carry) id = std::string(id.size() + 1, FIRST);
    };

    for (int SignalIndex = 0; SignalIndex < circuit.NumberOfSignals;
         ++SignalIndex) {
      int root = circuit.signals_[SignalIndex].ReplacedBy;
      while (root != -1 && circuit.signals_[root].Deleted && circuit.signals_[root].ReplacedBy != -1 && circuit.signals_[root].ReplacedBy != root) {
        root = circuit.signals_[root].ReplacedBy;
      }

      if (root != -1 && !circuit.signals_[root].Deleted && (circuit.signals_[SignalIndex].is_waveform_allowed || (uint64_t)SignalIndex == clock_signal_index_))
      {
        std::string signal_name = circuit.signals_[SignalIndex].Name;

        if (signal_name != "1'b0" && signal_name != "1'b1" &&
          signal_name != "1'h0" && signal_name != "1'h1") {

          if (root_to_id_[root] == "") {
            root_to_id_[root] = id;
            vcd_signal_indices_.push_back(root);

            if ((uint64_t)root == clock_signal_index_)
              clock_signal_id_ = id;

            increment_id();
          }

          root_to_id_[SignalIndex] = root_to_id_[root];

          if ((uint64_t)SignalIndex == clock_signal_index_)
            clock_signal_id_ = root_to_id_[root];
        }
      }
    }

    // Group signals whose names end with _N_ or [N] into VCD bus declarations.
    // Any two or more roots sharing the same base name are grouped; missing
    // bit indices between 0 and the highest present index are filled with 0.
    // For _A__B_ patterns the base name is also normalised: foo_3_ -> foo[3].
    auto parse_bus_bit = [](const std::string& name) -> std::pair<std::string, int> {
      // [N] suffix (e.g. addr[5])
      if (!name.empty() && name.back() == ']') {
        size_t lb = name.rfind('[');
        if (lb != std::string::npos && lb > 0) {
          std::string idx = name.substr(lb + 1, name.size() - lb - 2);
          if (!idx.empty() && std::all_of(idx.begin(), idx.end(), ::isdigit))
            return {name.substr(0, lb), std::stoi(idx)};
        }
      }
      // _N_ suffix (e.g. addr_5_)
      if (name.size() >= 3 && name.back() == '_') {
        size_t us = name.rfind('_', name.size() - 2);
        if (us != std::string::npos && us > 0) {
          std::string idx = name.substr(us + 1, name.size() - us - 2);
          if (!idx.empty() && std::all_of(idx.begin(), idx.end(), ::isdigit))
            return {name.substr(0, us), std::stoi(idx)};
        }
      }
      return {"", -1};
    };

    // Scan all waveform-allowed signals by their own name (not their root's name)
    // so that bus bits are detected even when the root has an unrelated internal
    // name (pruned / replaced signals whose root is a constant or internal net).
    struct BusCandidate { int sig_idx; int bit; uint64_t value_src; };
    std::map<std::string, std::vector<BusCandidate>> bus_candidates;

    for (int i = 0; i < circuit.NumberOfSignals; ++i) {
      if (!circuit.signals_[i].is_waveform_allowed) continue;
      if ((uint64_t)i == clock_signal_index_) continue;
      const std::string& sname = circuit.signals_[i].Name;
      if (sname == "1'b0" || sname == "1'b1" || sname == "1'h0" || sname == "1'h1") continue;
      auto [base, bit] = parse_bus_bit(sname);
      if (bit < 0) continue;
      int r = circuit.signals_[i].ReplacedBy;
      while (r != -1 && circuit.signals_[r].Deleted && circuit.signals_[r].ReplacedBy != -1 && circuit.signals_[r].ReplacedBy != r)
        r = circuit.signals_[r].ReplacedBy;
      uint64_t value_src = (r != -1 && !circuit.signals_[r].Deleted) ? (uint64_t)r : UINT64_MAX;
      bus_candidates[base].push_back({i, bit, value_src});
    }

    std::unordered_set<int> bus_member_signals;

    for (auto& [base, cands] : bus_candidates) {
      // Deduplicate by bit index, keeping the best (non-UINT64_MAX) value source.
      std::map<int, uint64_t> bit_to_src;
      for (const auto& c : cands) {
        auto it = bit_to_src.find(c.bit);
        if (it == bit_to_src.end())
          bit_to_src[c.bit] = c.value_src;
        else if (it->second == UINT64_MAX && c.value_src != UINT64_MAX)
          it->second = c.value_src;
      }
      if (bit_to_src.size() < 2) continue;

      int msb = bit_to_src.rbegin()->first;
      VcdBusGroup group;
      group.id = id; group.base_name = base; group.msb = msb;
      group.value_sources.assign(msb + 1, UINT64_MAX);
      for (const auto& [bit, src] : bit_to_src)
        group.value_sources[bit] = src;
      increment_id();
      vcd_bus_groups_.push_back(std::move(group));

      for (const auto& c : cands)
        bus_member_signals.insert(c.sig_idx);
    }

    // Convert _N_ suffixes in bus base names to [N] (handles _A__B_ -> [A][B]).
    for (auto& group : vcd_bus_groups_) {
      std::string name = group.base_name;
      std::string tail;
      while (name.size() >= 3 && name.back() == '_') {
        size_t us = name.rfind('_', name.size() - 2);
        if (us == std::string::npos || us == 0) break;
        std::string idx = name.substr(us + 1, name.size() - us - 2);
        if (idx.empty() || !std::all_of(idx.begin(), idx.end(), ::isdigit)) break;
        tail = "[" + idx + "]" + tail;
        name = name.substr(0, us);
      }
      group.base_name = name + tail;
    }

    // Clear root_to_id_ for each bus member signal (matched by its own name).
    for (int i : bus_member_signals)
      root_to_id_[i] = "";

    // For bus members that are their own canonical root, also clear all aliases
    // so that the root does not remain in vcd_signal_indices_ with a blank ID.
    std::unordered_set<uint64_t> bus_self_roots;
    for (const auto& group : vcd_bus_groups_) {
      for (uint64_t src : group.value_sources) {
        if (src != UINT64_MAX && bus_member_signals.count((int)src))
          bus_self_roots.insert(src);
      }
    }
    for (int i = 0; i < circuit.NumberOfSignals; ++i) {
      if (root_to_id_[i].empty()) continue;
      int r = circuit.signals_[i].ReplacedBy;
      while (r != -1 && circuit.signals_[r].Deleted && circuit.signals_[r].ReplacedBy != -1 && circuit.signals_[r].ReplacedBy != r)
        r = circuit.signals_[r].ReplacedBy;
      if (r != -1 && bus_self_roots.count((uint64_t)r))
        root_to_id_[i] = "";
    }

    // Rebuild vcd_signal_indices_: keep roots that still have at least one
    // waveform-allowed non-cleared signal declaring them as a scalar.
    std::unordered_set<uint64_t> declared_roots;
    for (int i = 0; i < circuit.NumberOfSignals; ++i) {
      if (root_to_id_[i].empty()) continue;
      if (!circuit.signals_[i].is_waveform_allowed && (uint64_t)i != clock_signal_index_) continue;
      int r = circuit.signals_[i].ReplacedBy;
      while (r != -1 && circuit.signals_[r].Deleted && circuit.signals_[r].ReplacedBy != -1 && circuit.signals_[r].ReplacedBy != r)
        r = circuit.signals_[r].ReplacedBy;
      if (r != -1 && !circuit.signals_[r].Deleted)
        declared_roots.insert((uint64_t)r);
    }
    std::vector<uint64_t> new_sigs;
    for (uint64_t root : vcd_signal_indices_) {
      if (declared_roots.count(root))
        new_sigs.push_back(root);
    }
    vcd_signal_indices_ = std::move(new_sigs);
  }
}

void Hardware::Simulate::All(const CircuitStruct& Circuit,
                             const Settings& settings, SharedData& SharedData,
                             std::vector<Probe>& extended_probes,
                             std::vector<Enabler>& enabler,
                             std::vector<uint64_t>& enabler_evaluation_order,
                             Simulation& simulation, int SimulationIndex,
                             boost::mt19937& ThreadRng) {
  uint64_t number_of_groups = settings.GetNumberOfGroups();
  uint64_t bit_index, group_index, input_index, share_index, signal_index,
      value_index;

  int i;
  int InputIndex;
  int OutputIndex;
  int DepthIndex;
  int CellIndex;
  uint64_t Value;
  int NumberOfWaitedClockCycles;
  uint64_t Active;
	uint64_t memory_index;
  std::vector<uint64_t> Select(number_of_groups);
  std::string ErrorMessage;
  uint64_t probe_index = 0;
  unsigned int clock_cycle;
  std::vector<uint64_t> input_values, ram_values;
  std::vector<std::unique_ptr<uint64_t[]>*> input_indices;
  std::vector<uint64_t> temp_signal_values_;
  std::vector<uint64_t> old_values;

  // assigning inputs (fixed/random/etc)
  boost::uniform_int<uint64_t> ThreadDist(0,
                                          std::numeric_limits<uint64_t>::max());
  boost::variate_generator<boost::mt19937&, boost::uniform_int<uint64_t>>
      ThreadPrng(ThreadRng, ThreadDist);

  Sharing input_sharing(
      settings.input_finite_field.base, settings.input_finite_field.exponent,
      settings.input_finite_field.irreducible_polynomial, ThreadRng);
  Sharing output_sharing(
      settings.output_finite_field.base, settings.output_finite_field.exponent,
      settings.output_finite_field.irreducible_polynomial, ThreadRng);
  uint64_t input_element_size =
      std::ceil(std::log2l(settings.input_finite_field.base)) *
      settings.input_finite_field.exponent;
  uint64_t output_element_size =
      std::ceil(std::log2l(settings.output_finite_field.base)) *
      settings.output_finite_field.exponent;
  std::vector<uint64_t>::iterator it;
  std::vector<uint64_t> random_bitsliced_polynomial;
  std::vector<std::vector<uint64_t>>* always_random_inputs_indices_;

  if (settings.input_finite_field.base == 2) {
    for (group_index = 0; group_index < number_of_groups; ++group_index) {
      for (value_index = 0; value_index < settings.GetNumberOfBitsPerGroup() /
                                              input_element_size;
           value_index++) {
        random_bitsliced_polynomial =
            input_sharing.SampleBooleanRandomBitslicedPolynomial();
        std::move(random_bitsliced_polynomial.begin(),
                  random_bitsliced_polynomial.end(),
                  SharedData.group_values_[group_index].begin() +
                      value_index * input_element_size);
      }
    }
  } else {
    for (group_index = 0; group_index < number_of_groups; ++group_index) {
      for (value_index = 0; value_index < settings.GetNumberOfBitsPerGroup() /
                                              input_element_size;
           value_index++) {
        random_bitsliced_polynomial =
            input_sharing.SampleRandomBitslicedPolynomial();
        std::move(random_bitsliced_polynomial.begin(),
                  random_bitsliced_polynomial.end(),
                  SharedData.group_values_[group_index].begin() +
                      value_index * input_element_size);
      }
    }
  }

  for (group_index = 0; group_index < number_of_groups; ++group_index) {
    for (value_index = 0; value_index < settings.GetNumberOfBitsPerGroup();
         value_index++) {
      switch (settings.GetGroupBit(group_index, value_index)) {
        case vlog_bit_t::zero:
          SharedData.group_values_[group_index][value_index] =
              0x0000000000000000;
          break;
        case vlog_bit_t::one:
          SharedData.group_values_[group_index][value_index] =
              0xffffffffffffffff;
          break;
        default:
          break;
      }
    }

    Select[group_index] = 0;
  }

  for (bit_index = 0; bit_index < 64; bit_index++) {
    simulation.selected_groups_[SimulationIndex * 64 + bit_index] =
        ThreadPrng() % number_of_groups;
    Select[simulation.selected_groups_[SimulationIndex * 64 + bit_index]] |=
        SharedData.one_in_64_[bit_index];
  }

  std::vector<uint64_t> group_input_values(settings.GetNumberOfBitsPerGroup());
  for (bit_index = 0; bit_index < settings.GetNumberOfBitsPerGroup(); ++bit_index) {
    for (group_index = 0; group_index < number_of_groups; ++group_index) {
      group_input_values[bit_index] |=
        SharedData.group_values_[group_index][bit_index] & Select[group_index];
    }
  }
  for (memory_index = 0 ; memory_index < SharedData.memories_.size() ; ++memory_index) {
    SharedData.memories_[memory_index].set_input_values(group_input_values);
    SharedData.memories_[memory_index].set_prng(&ThreadRng);
  }
  std::vector<uint64_t> bitsliced_element(input_element_size);
  for (auto& shared_value : SharedData.selected_group_values) {
    std::fill(bitsliced_element.begin(), bitsliced_element.end(), 0);
    for (bit_index = 0; bit_index < input_element_size; ++bit_index) {
      for (group_index = 0; group_index < number_of_groups; ++group_index) {
        bitsliced_element[bit_index] |=
            SharedData.group_values_[group_index][shared_value.first[bit_index]] &
            Select[group_index];
      }
    }
    if (shared_value.second.size() > 1) {
      shared_value.second = input_sharing.EncodeBitsliced(
          bitsliced_element, shared_value.second.size(),
          settings.input_finite_field.is_additive);
    } else {
      shared_value.second[0] = bitsliced_element;
    }
  }
  // std::cout << "Share: " << SharedData.selected_group_values[0] // Group
  //                                                           [0] // Share
  //                                                           [0] // Index
  // << std::endl;



  NumberOfWaitedClockCycles = -1;

  if (settings.IsWaveformSimulation()) {
    Hardware::Simulate::GenerateVCDfile(
        Circuit,
        settings.simulation.simulations_to_write,
        SimulationIndex + simulation.number_of_processed_simulations / 64,
        "simulation", simulation.topmodule_name_, simulation);
  }
  Active = FullOne;
  if (settings.GetClkEdge() == clk_edge_t::rising)
    SharedData.signal_values_[simulation.clock_signal_index_] = 0;
  else if (settings.GetClkEdge() == clk_edge_t::falling)
    SharedData.signal_values_[simulation.clock_signal_index_] = Active;

  for (clock_cycle = 0; clock_cycle < settings.GetNumberOfClockCycles();
       clock_cycle++) {
    temp_signal_values_ = SharedData.signal_values_;

    if (settings.GetClkEdge() == clk_edge_t::rising)
      temp_signal_values_[simulation.clock_signal_index_] = Active;
    else if (settings.GetClkEdge() == clk_edge_t::falling)
      temp_signal_values_[simulation.clock_signal_index_] = 0;
    else  // if (settings.GetClkEdge() == clk_edge_t::falling)
    {
      if (clock_cycle & 1)
        temp_signal_values_[simulation.clock_signal_index_] = Active;
      else
        temp_signal_values_[simulation.clock_signal_index_] = 0;
    }

    // ----------- evaluate the combinational circuit providing the clock of
    // registers

    for (DepthIndex = 1; DepthIndex <= Circuit.MaxDepth; DepthIndex++) {
      for (i = 0; i < Circuit.NumberOfClockCellsInDepth[DepthIndex]; i++) {
        CellIndex = Circuit.ClockCellsInDepth[DepthIndex][i];

        if (!Circuit.cells_[CellIndex].type->IsLatch()) {
          input_values.resize(
              Circuit.cells_[CellIndex].type->GetNumberOfInputs());

          for (InputIndex = 0;
               InputIndex <
               (int)Circuit.cells_[CellIndex].type->GetNumberOfInputs();
               InputIndex++)
            input_values[InputIndex] =
                temp_signal_values_[Circuit.cells_[CellIndex]
                                        .Inputs[InputIndex]];
        } else {
          input_values.resize(
              Circuit.cells_[CellIndex].type->GetNumberOfInputs() +
              Circuit.cells_[CellIndex].type->GetNumberOfOutputs());

          for (InputIndex = 0;
               InputIndex <
               (int)Circuit.cells_[CellIndex].type->GetNumberOfInputs();
               InputIndex++)
            input_values[InputIndex] =
                temp_signal_values_[Circuit.cells_[CellIndex]
                                        .Inputs[InputIndex]];

          for (OutputIndex = 0;
               OutputIndex <
               (int)Circuit.cells_[CellIndex].type->GetNumberOfOutputs();
               OutputIndex++)
            input_values[Circuit.cells_[CellIndex].type->GetNumberOfInputs() +
                         OutputIndex] =
                temp_signal_values_[Circuit.cells_[CellIndex]
                                        .Outputs[OutputIndex]];
        }

        Circuit.cells_[CellIndex].Precomp(input_values);
        for (OutputIndex = 0;
             OutputIndex <
             (int)Circuit.cells_[CellIndex].type->GetNumberOfOutputs();
             OutputIndex++)
          if (Circuit.cells_[CellIndex].Outputs[OutputIndex] != -1) {
            Value = Circuit.cells_[CellIndex].Eval(OutputIndex, input_values);
            if (!simulation.fault_set.empty()) {
              simulation.fault_set[0].TryToInduceFaults(
                  Value, Circuit.cells_[CellIndex].Outputs[OutputIndex],
                  clock_cycle);
            }
            temp_signal_values_[Circuit.cells_[CellIndex]
                                    .Outputs[OutputIndex]] = Value;
          }
      }
    }

    // ----------- evaluate the registers
    for (uint64_t reg_idx : Circuit.regs_) {
      input_values.resize(Circuit.cells_[reg_idx].type->GetNumberOfInputs() +
                          Circuit.cells_[reg_idx].type->GetNumberOfOutputs());

      for (InputIndex = 0;
           InputIndex < (int)Circuit.cells_[reg_idx].type->GetNumberOfInputs();
           InputIndex++) {
        input_values[InputIndex] =
            SharedData
                .signal_values_[Circuit.cells_[reg_idx].Inputs[InputIndex]];
      }

      InputIndex = *Circuit.cells_[reg_idx].type->GetClock();

      switch (Circuit.cells_[reg_idx].type->GetClkEdge()) {
        case clk_edge_t::rising:
          input_values[InputIndex] = ~input_values[InputIndex];
          input_values[InputIndex] &=
              temp_signal_values_[Circuit.cells_[reg_idx].Inputs[InputIndex]];
          break;
        case clk_edge_t::falling:
          input_values[InputIndex] = ~input_values[InputIndex];
          input_values[InputIndex] |=
              temp_signal_values_[Circuit.cells_[reg_idx].Inputs[InputIndex]];
          break;
        default:
          input_values[InputIndex] ^=
              temp_signal_values_[Circuit.cells_[reg_idx].Inputs[InputIndex]];
          break;
      }

      for (OutputIndex = 0;
           OutputIndex <
           (int)Circuit.cells_[reg_idx].type->GetNumberOfOutputs();
           OutputIndex++)
        input_values[Circuit.cells_[reg_idx].type->GetNumberOfInputs() +
                     OutputIndex] =
            SharedData.register_values_[Circuit.cells_[reg_idx]
                                            .RegValueIndexes[OutputIndex]];

      Circuit.cells_[reg_idx].Precomp(input_values);
      for (OutputIndex = 0;
           OutputIndex <
           (int)Circuit.cells_[reg_idx].type->GetNumberOfOutputs();
           OutputIndex++) {
        Value = Circuit.cells_[reg_idx].Eval(OutputIndex, input_values);
        if (!simulation.fault_set.empty()) {
          simulation.fault_set[0].TryToInduceFaults(
              Value, Circuit.cells_[reg_idx].Outputs[OutputIndex], clock_cycle);
        }

        if (clock_cycle == 0)
          SharedData.register_values_[Circuit.cells_[reg_idx]
                                          .RegValueIndexes[OutputIndex]] = 0;
        else
          SharedData.register_values_[Circuit.cells_[reg_idx]
                                          .RegValueIndexes[OutputIndex]] =
              Value;
      }
    }

	// ----------- evaluate memory components
	for (memory_index = 0; memory_index<Circuit.rams_.size();++memory_index) {
      int ram_index = Circuit.rams_[memory_index];

	  input_values.resize(Circuit.cells_[ram_index].type->GetNumberOfInputs());

	  for (InputIndex = 0; InputIndex < (int)(Circuit.cells_[ram_index].type->GetNumberOfInputs()); InputIndex++) {
		  input_values[InputIndex] = SharedData.signal_values_[Circuit.cells_[ram_index].Inputs[InputIndex]];
	  }

	  InputIndex = *Circuit.cells_[ram_index].type->GetClock();

	  switch (Circuit.cells_[ram_index].type->GetClkEdge()) {
	    case clk_edge_t::rising:
  		  input_values[InputIndex] = ~input_values[InputIndex];
		    input_values[InputIndex] &=
  			  temp_signal_values_[Circuit.cells_[ram_index].Inputs[InputIndex]];
		    break;
	    case clk_edge_t::falling:
  		  input_values[InputIndex] &=
			    ~temp_signal_values_[Circuit.cells_[ram_index].Inputs[InputIndex]];
		    break;
	    default:
  		  input_values[InputIndex] ^=
			    temp_signal_values_[Circuit.cells_[ram_index].Inputs[InputIndex]];
		    break;
	  }
    ram_values = SharedData.memories_[memory_index].Evaluate(input_values[InputIndex], input_values);
    // TODO: Faults on ram outputs

    for (OutputIndex = 0; OutputIndex < (int)(Circuit.cells_[ram_index].type->GetNumberOfOutputs()); OutputIndex++){
      SharedData.ram_values_[Circuit.cells_[ram_index].RegValueIndexes[OutputIndex]] = ram_values[OutputIndex];
    }
	}

	SharedData.signal_values_[simulation.clock_signal_index_] =
		temp_signal_values_[simulation.clock_signal_index_];

    // ----------- applying always random inputs
    if (SharedData
            .signal_values_[simulation.clock_signal_index_]) {  // rising edge
      always_random_inputs_indices_ =
          &simulation.always_random_inputs_rising_edge_indices_;
    } else {  // falling edge
      always_random_inputs_indices_ =
          &simulation.always_random_inputs_falling_edge_indices_;
    }

    if (settings.input_finite_field.base == 2) {
      for (const std::vector<uint64_t>& element :
           *always_random_inputs_indices_) {
        random_bitsliced_polynomial =
            input_sharing.SampleBooleanRandomBitslicedPolynomial();

        for (input_index = 0; input_index < input_element_size; ++input_index) {
          SharedData.signal_values_[element[input_index]] =
              random_bitsliced_polynomial[input_index];
        }
      }
    } else {
      for (const std::vector<uint64_t>& element :
           *always_random_inputs_indices_) {
        random_bitsliced_polynomial =
            input_sharing.SampleRandomBitslicedPolynomial();

        for (input_index = 0; input_index < input_element_size; ++input_index) {
          SharedData.signal_values_[element[input_index]] =
              random_bitsliced_polynomial[input_index];
        }
      }
    }

    // ----------- applying the initial inputs
    if (clock_cycle < SharedData.input_sequence_.size()) {
      for (InputAssignment& input_assignment :
           SharedData.input_sequence_[clock_cycle]) {
        if (input_assignment.signal_values_.empty()) {
          if (input_assignment.is_inverted_) {
            for (input_index = 0;
                 input_index < input_assignment.signal_indices_.size();
                 ++input_index) {
              SharedData.signal_values_[input_assignment
                                            .signal_indices_[input_index]] =
                  ~SharedData
                       .selected_group_values[input_assignment.group_indices_]
                                             [input_assignment.share_index_]
                                             [input_index];
            }
          } else {
            for (input_index = 0;
                 input_index < input_assignment.signal_indices_.size();
                 ++input_index) {
              SharedData.signal_values_[input_assignment
                                            .signal_indices_[input_index]] =
                  SharedData
                      .selected_group_values[input_assignment.group_indices_]
                                            [input_assignment.share_index_]
                                            [input_index];
            }
          }
          // TODO: compute inversion under the correct galois field
        } else {
          for (input_index = 0;
               input_index < input_assignment.signal_values_.size();
               ++input_index) {
            switch (input_assignment.signal_values_[input_index]) {
              case vlog_bit_t::zero:
                SharedData.signal_values_[input_assignment
                                              .signal_indices_[input_index]] =
                    0;
                break;
              case vlog_bit_t::one:
                SharedData.signal_values_[input_assignment
                                              .signal_indices_[input_index]] =
                    FullOne;
                break;
              case vlog_bit_t::random:
                SharedData.signal_values_[input_assignment
                                              .signal_indices_[input_index]] =
                    ThreadPrng();
                break;
              default:
                break;
            }
          }
        }
      }
    }

    // ----------- applying the register outputs to the output signals
    for (uint64_t reg_idx : Circuit.regs_) {
      for (OutputIndex = 0;
           OutputIndex <
           (int)Circuit.cells_[reg_idx].type->GetNumberOfOutputs();
           OutputIndex++) {
        if (Circuit.cells_[reg_idx].Outputs[OutputIndex] != -1) {
          SharedData
              .signal_values_[Circuit.cells_[reg_idx].Outputs[OutputIndex]] =
              SharedData.register_values_[Circuit.cells_[reg_idx]
                                              .RegValueIndexes[OutputIndex]];
        }
      }
    }

	// ----------- applying the ram outputs to the output signals
	for (memory_index = 0;memory_index<Circuit.rams_.size();++memory_index) {
		int ram_index = Circuit.rams_[memory_index];
		for (OutputIndex = 0; OutputIndex < (int)(Circuit.cells_[ram_index].type->GetNumberOfOutputs()); OutputIndex++) {
			if (Circuit.cells_[ram_index].Outputs[OutputIndex] != -1) {
				SharedData.signal_values_[Circuit.cells_[ram_index].Outputs[OutputIndex]] = SharedData.ram_values_[Circuit.cells_[ram_index].RegValueIndexes[OutputIndex]];
			}
		}
	}

    // ----------- evaluate the circuit

    for (DepthIndex = 1; DepthIndex <= Circuit.MaxDepth; DepthIndex++) {
      for (i = 0; i < Circuit.NumberOfCellsInDepth[DepthIndex]; i++) {
        CellIndex = Circuit.CellsInDepth[DepthIndex][i];

        if (!Circuit.cells_[CellIndex].type->IsLatch()) {
          input_values.resize(
              Circuit.cells_[CellIndex].type->GetNumberOfInputs());

          for (InputIndex = 0;
               InputIndex <
               (int)Circuit.cells_[CellIndex].type->GetNumberOfInputs();
               InputIndex++)
            input_values[InputIndex] =
                SharedData.signal_values_[Circuit.cells_[CellIndex]
                                              .Inputs[InputIndex]];
        } else {
          input_values.resize(
              Circuit.cells_[CellIndex].type->GetNumberOfInputs() +
              Circuit.cells_[CellIndex].type->GetNumberOfOutputs());

          for (InputIndex = 0;
               InputIndex <
               (int)Circuit.cells_[CellIndex].type->GetNumberOfInputs();
               InputIndex++)
            input_values[InputIndex] =
                SharedData.signal_values_[Circuit.cells_[CellIndex]
                                              .Inputs[InputIndex]];

          for (OutputIndex = 0;
               OutputIndex <
               (int)Circuit.cells_[CellIndex].type->GetNumberOfOutputs();
               OutputIndex++)
            input_values[Circuit.cells_[CellIndex].type->GetNumberOfInputs() +
                         OutputIndex] =
                SharedData.signal_values_[Circuit.cells_[CellIndex]
                                              .Outputs[OutputIndex]];
        }

        Circuit.cells_[CellIndex].Precomp(input_values);
        for (OutputIndex = 0;
             OutputIndex <
             (int)Circuit.cells_[CellIndex].type->GetNumberOfOutputs();
             OutputIndex++)
          if (Circuit.cells_[CellIndex].Outputs[OutputIndex] != -1) {
            Value = Circuit.cells_[CellIndex].Eval(OutputIndex, input_values);
            if (!simulation.fault_set.empty()) {
              simulation.fault_set[0].TryToInduceFaults(
                  Value, Circuit.cells_[CellIndex].Outputs[OutputIndex],
                  clock_cycle);
            }
            SharedData.signal_values_[Circuit.cells_[CellIndex]
                                          .Outputs[OutputIndex]] = Value;
          }
      }
    }

    // ----------- storing the probe values in simualtion memory
    while ((probe_index < extended_probes.size()) &&
           (extended_probes[probe_index].GetCycle() < clock_cycle)) {
      ++probe_index;
    }

    while ((probe_index < extended_probes.size()) &&
           (extended_probes[probe_index].GetCycle() == clock_cycle)) {
      simulation.probe_values_[probe_index][SimulationIndex] =
          SharedData.signal_values_[extended_probes[probe_index]
                                        .GetSignalIndices()[0]];
      ++probe_index;
    }

    // Here, we store the result during one clock cycle in a vcd file
    if (settings.IsWaveformSimulation()) {
      Hardware::Simulate::WriteVCDfile(
          Circuit, settings.simulation.simulations_to_write, SharedData, simulation,
          SimulationIndex + simulation.number_of_processed_simulations / 64,
          clock_cycle, "simulation", settings, old_values);
    }
    // ----------- check the conditions to terminate the simulation
    if (settings.GetEndConditionClockCycles())
      Active = (clock_cycle >= settings.GetEndConditionClockCycles())
                   ? 0
                   : FullOne;
    else if(settings.GetEndConditionSignalValuePairs().size() > 0) {
      // During the grace window (clock_cycle < end_condition_grace_cycles), leave Active
      // untouched (it stays FullOne, its initial value) instead of evaluating the end-condition
      // signals at all -- works around PROLEAD's own clock_cycle==0 register bootstrap glitch
      // (Simulate.cpp's clock_cycle == 0 special case, which force-zeroes every register's Q/QN
      // pins independently instead of deriving QN = NOT(Q)), which can make a synthesized gate
      // reading a flip-flop's QN pin glitch high for exactly one spurious cycle. Since Active is
      // only ever ANDed cycle-over-cycle and never reset back to true, that single glitchy cycle
      // would otherwise permanently and incorrectly latch the end condition. Once
      // clock_cycle >= end_condition_grace_cycles, behavior is identical to before this field
      // existed.
      if (clock_cycle >= settings.GetEndConditionGraceCycles()) {
        uint64_t Next_Active = 0;
        for (std::pair<uint64_t, uint64_t>& end_condition_signal :
             simulation.end_condition_signals_) {
                Next_Active |= SharedData.signal_values_[end_condition_signal.first] ^
                    end_condition_signal.second;
             }
        Active &= Next_Active;
      }
    } else {
      Active = 0;
    }
    if (Active == 0) {
      if (NumberOfWaitedClockCycles == -1)
        NumberOfWaitedClockCycles = 0;
      else
        NumberOfWaitedClockCycles++;
    }
    if (NumberOfWaitedClockCycles == (int)settings.GetNumberOfWaitCycles()) {
      // ClockCyclesTook = ClockCycle;
      break;
    } else if ((clock_cycle == (settings.GetNumberOfClockCycles() - 1)) &&
               (NumberOfWaitedClockCycles <
                (int)settings.GetNumberOfWaitCycles())) {
      // ClockCyclesTook = ClockCycle + 1;
      break;
    }

    if (settings.GetClkEdge() == clk_edge_t::rising)
      SharedData.signal_values_[simulation.clock_signal_index_] = 0;
    else if (settings.GetClkEdge() == clk_edge_t::falling)
      SharedData.signal_values_[simulation.clock_signal_index_] = FullOne;

    if ((settings.GetClkEdge() == clk_edge_t::rising) ||
        (settings.GetClkEdge() == clk_edge_t::falling)) {
      // ----------- evaluate the combinational circuit providing the clock of
      // registers

      for (DepthIndex = 1; DepthIndex <= Circuit.MaxDepth; DepthIndex++) {
        for (i = 0; i < Circuit.NumberOfClockCellsInDepth[DepthIndex]; i++) {
          CellIndex = Circuit.ClockCellsInDepth[DepthIndex][i];

          if (!Circuit.cells_[CellIndex].type->IsLatch()) {
            input_values.resize(
                Circuit.cells_[CellIndex].type->GetNumberOfInputs());

            for (InputIndex = 0;
                 InputIndex <
                 (int)Circuit.cells_[CellIndex].type->GetNumberOfInputs();
                 InputIndex++)
              input_values[InputIndex] =
                  SharedData.signal_values_[Circuit.cells_[CellIndex]
                                                .Inputs[InputIndex]];
          } else {
            input_values.resize(
                Circuit.cells_[CellIndex].type->GetNumberOfInputs() +
                Circuit.cells_[CellIndex].type->GetNumberOfOutputs());

            for (InputIndex = 0;
                 InputIndex <
                 (int)Circuit.cells_[CellIndex].type->GetNumberOfInputs();
                 InputIndex++)
              input_values[InputIndex] =
                  SharedData.signal_values_[Circuit.cells_[CellIndex]
                                                .Inputs[InputIndex]];

            for (OutputIndex = 0;
                 OutputIndex <
                 (int)Circuit.cells_[CellIndex].type->GetNumberOfOutputs();
                 OutputIndex++)
              input_values[Circuit.cells_[CellIndex].type->GetNumberOfInputs() +
                           OutputIndex] =
                  SharedData.signal_values_[Circuit.cells_[CellIndex]
                                                .Outputs[OutputIndex]];
          }

          Circuit.cells_[CellIndex].Precomp(input_values);
          for (OutputIndex = 0;
               OutputIndex <
               (int)Circuit.cells_[CellIndex].type->GetNumberOfOutputs();
               OutputIndex++)
            if (Circuit.cells_[CellIndex].Outputs[OutputIndex] != -1) {
              Value = Circuit.cells_[CellIndex].Eval(OutputIndex, input_values);
              if (!simulation.fault_set.empty()) {
                simulation.fault_set[0].TryToInduceFaults(
                    Value, Circuit.cells_[CellIndex].Outputs[OutputIndex],
                    clock_cycle);
              }
              SharedData.signal_values_[Circuit.cells_[CellIndex]
                                            .Outputs[OutputIndex]] = Value;
            }
        }
      }
    }
  }  //END SIMULATION LOOP



  // evaluate the enabler
  for (uint64_t enabler_index : enabler_evaluation_order) {
    input_indices = enabler[enabler_index].GetInputSignalIndices();
    input_values.resize(input_indices.size());

    for (signal_index = 0; signal_index < input_indices.size();
         ++signal_index) {
      input_values[signal_index] =
          (*(input_indices[signal_index]))[SimulationIndex];
    }

    if (enabler[enabler_index].CheckFunctions()) {
      simulation.glitch_values_[enabler_index][SimulationIndex] =
          enabler[enabler_index].EvaluateGlitch(input_values);
      simulation.propagation_values_[enabler_index][SimulationIndex] =
          enabler[enabler_index].EvaluatePropagation(input_values);
    } else {
      simulation.glitch_values_[enabler_index][SimulationIndex] =
          0xffffffffffffffff;
      simulation.propagation_values_[enabler_index][SimulationIndex] =
          0xffffffffffffffff;
    }
  }

  if (settings.IsWaveformSimulation()) {
    Hardware::Simulate::FinalizeVCDfile(
      settings.GetNumberOfClockCycles(),
      settings.simulation.simulations_to_write,
      SimulationIndex + simulation.number_of_processed_simulations / 64,
      "simulation");
  }

  uint64_t number_of_output_shares =
      simulation.output_share_signal_indices_.size();

  if (!simulation.fault_detection_flags_.empty()) {
    simulation.is_simulation_faulty_[SimulationIndex] = 0;
    for (std::pair<uint64_t, uint64_t>& fault_detection_flag :
         simulation.fault_detection_flags_) {
      simulation.is_simulation_faulty_[SimulationIndex] |=
          SharedData.signal_values_[fault_detection_flag.first] ^
          fault_detection_flag.second;
    }
    simulation.is_simulation_faulty_[SimulationIndex] =
        ~simulation.is_simulation_faulty_[SimulationIndex];
  }

  if (number_of_output_shares) {
    uint64_t number_of_group_values =
        simulation.output_share_signal_indices_[0].size();
    std::vector<std::vector<uint64_t>> bitsliced_shared_output_value(
        number_of_output_shares, std::vector<uint64_t>(output_element_size));
    std::vector<uint64_t> bitsliced_unshared_output_value;
    std::vector<vlog_bit_t> expected_unshared_output_value;
    bitsliced_shared_output_value.resize(number_of_output_shares);

    for (value_index = 0; value_index < number_of_group_values; ++value_index) {
      for (share_index = 0; share_index < number_of_output_shares;
           ++share_index) {
        for (bit_index = 0; bit_index < output_element_size; ++bit_index) {
          bitsliced_shared_output_value[share_index][bit_index] =
              SharedData
                  .signal_values_[simulation.output_share_signal_indices_
                                      [share_index][value_index][bit_index]];
        }
      }

      bitsliced_unshared_output_value = output_sharing.DecodeBitsliced(
          bitsliced_shared_output_value,
          settings.output_finite_field.is_additive);

      for (bit_index = 0; bit_index < 64; ++bit_index) {
        if ((simulation.is_simulation_faulty_[SimulationIndex] &
             SharedData.one_in_64_[bit_index]) == 0) {
          expected_unshared_output_value =
              simulation.expected_unshared_output_values_
                  [simulation.selected_groups_[SimulationIndex * 64 +
                                               bit_index]][value_index];

          for (input_index = 0;
               input_index < expected_unshared_output_value.size();
               ++input_index) {
            if (((expected_unshared_output_value[input_index] == vlog_bit_t::zero) &&
                 (bitsliced_unshared_output_value[input_index] & SharedData.one_in_64_[bit_index])) ||
                ((expected_unshared_output_value[input_index] == vlog_bit_t::one) &&
                 ((bitsliced_unshared_output_value[input_index] & SharedData.one_in_64_[bit_index]) == 0))) {
#pragma omp critical
              throw std::runtime_error(
                  "Error while simulating the circuit. The received output "
                  "does not match the expected output!");
            }
          }
        }
      }
    }
  }
  for (memory_index = 0 ; memory_index < SharedData.memories_.size() ; ++memory_index )
    SharedData.memories_[memory_index].Reset();
}

void Hardware::Simulate::GenerateVCDfile(const CircuitStruct& Circuit,
                                         std::pair<unsigned int, unsigned int> simulations_to_write,
                                         int SimulationIndex,
                                         std::string file_name,
                                         std::string topmodule_name,
                                         Simulation& simulation) {
  std::string signal_name;
  unsigned int BitIndex;

  for (BitIndex = simulations_to_write.first; BitIndex <= simulations_to_write.second; BitIndex++) {
    std::ofstream VCDFile(file_name + "_" +
                          std::to_string(SimulationIndex * 64 + BitIndex) +
                          ".vcd");
    VCDFile << "$version \n PROLEAD \n$end \n$timescale \n 1ps \n$end"
            << std::endl;
    VCDFile << "$scope \n module " << topmodule_name << " \n$end\n" << std::endl;

    for (int SignalIndex = 0; SignalIndex < Circuit.NumberOfSignals;
         ++SignalIndex) {
      if (simulation.root_to_id_[SignalIndex] != "" && (Circuit.signals_[SignalIndex].is_waveform_allowed || (uint64_t)SignalIndex == simulation.clock_signal_index_))
      {
        signal_name = Circuit.signals_[SignalIndex].Name;
        VCDFile << "$var wire 1 " << simulation.root_to_id_[SignalIndex] << " " << signal_name << " $end" << std::endl;
      }
    }

    for (const auto& group : simulation.vcd_bus_groups_) {
      VCDFile << "$var wire " << (group.msb + 1) << " " << group.id
              << " " << group.base_name << " [" << group.msb << ":0] $end" << std::endl;
    }

    VCDFile << "$upscope $end" << std::endl;
    VCDFile << "$enddefinitions $end" << std::endl;
    VCDFile.close();
  }
}

void Hardware::Simulate::WriteVCDfile(const CircuitStruct& Circuit,
                                      std::pair<unsigned int, unsigned int> simulations_to_write,
                                      SharedData& SharedData,
                                      Simulation& simulation,
                                      int SimulationIndex, int CycleIndex,
                                      std::string file_name, const Settings& settings,
                                      std::vector<uint64_t>& old_values) {
  uint64_t bit_index;
  bool value;
  bool empty_old_values = old_values.empty();

  for (bit_index = simulations_to_write.first; bit_index <= simulations_to_write.second; ++bit_index) {
    std::ofstream VCDFile;
    VCDFile.open(file_name + "_" +
                     std::to_string(SimulationIndex * 64 + bit_index) +
                     ".vcd",
                 std::ios_base::app);

    VCDFile << "#" << (2 * CycleIndex) * settings.GetVcdHalfPeriodPs() << std::endl;

    for (uint64_t root : simulation.vcd_signal_indices_) {
      if (root == simulation.clock_signal_index_) {
          VCDFile << (((settings.GetClkEdge() == clk_edge_t::both) && ((CycleIndex & 0x1) == 1)) // Simulate alternating edge
                      || settings.GetClkEdge() == clk_edge_t::rising // Simulate everything on rising edge
                      ? "1" : "0") << simulation.clock_signal_id_ << std::endl;
      } else {
          value = (SharedData.signal_values_[root] >> bit_index) & 0x1;
          VCDFile << value << simulation.root_to_id_[root] << std::endl;
      }
    }

    for (const auto& group : simulation.vcd_bus_groups_) {
      std::string bval = "b";
      for (int b = group.msb; b >= 0; --b) {
        uint64_t src = group.value_sources[b];
        bval += (src != UINT64_MAX && ((SharedData.signal_values_[src] >> bit_index) & 0x1))
                    ? '1' : '0';
      }
      VCDFile << bval << " " << group.id << std::endl;
    }

    if (settings.GetClkEdge() == clk_edge_t::rising) {
      VCDFile << "#" << (2 * CycleIndex + 1) * settings.GetVcdHalfPeriodPs() << std::endl;
      VCDFile << "0" << simulation.clock_signal_id_ << std::endl;
      VCDFile.close();
    }
  }
}

void Hardware::Simulate::FinalizeVCDfile(int CycleIndex, std::pair<unsigned int, unsigned int> simulations_to_write,
                                         int SimulationIndex, std::string file_name) {
  for (unsigned int BitIndex = simulations_to_write.first; BitIndex <= simulations_to_write.second; BitIndex++) {
    std::ofstream VCDFile;
    VCDFile.open(file_name + "_" +
                     std::to_string(SimulationIndex * 64 + BitIndex) + ".vcd",
                 std::ios_base::app);
    VCDFile << "#" << (2 * CycleIndex) * 5000 << std::endl;
    VCDFile.close();
  }
}
