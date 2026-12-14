#include "Hardware/Memory.hpp"

#include <iomanip>


namespace Hardware
{
  PortGroup::PortGroup(uint64_t number_of_address_bits,
                       uint64_t number_of_data_bits,
                       std::tuple<uint64_t, uint64_t, bool, bool> &group_config)
      : number_of_ports_(std::get<0>(group_config)),
        number_of_address_bits_(number_of_address_bits),
        number_of_data_bits_(number_of_data_bits),
        number_of_enable_bits_(std::get<1>(group_config)),
        write_mode_(std::get<2>(group_config)),
        transparency_(std::get<3>(group_config))
  {
    if (number_of_enable_bits_)
    {
      uint64_t lower_bound = number_of_data_bits_ / number_of_enable_bits_;
      uint64_t remainder = number_of_data_bits_ % number_of_enable_bits_;
      if (remainder){
        lower_bound += 1;
      }
      uint64_t responsible_enable_bit;
      for (uint64_t index = 0; index < number_of_data_bits_; ++index) {
        responsible_enable_bit = index / lower_bound;
        responsible_enable_bits_per_data_bit_.emplace_back(
            responsible_enable_bit);
      }
    }
  }

void PortGroup::ReadWithEnable(uint64_t clk_value,
    const std::vector<uint64_t>::const_iterator& addr_begin,
    std::vector<uint64_t>::iterator& read_begin,
    CompactMemoryTree* cmp) const {


  uint64_t address, enable_value;
  uint64_t mask = 1;
  std::vector<uint64_t> bitsliced_data_to_read(number_of_data_bits_, 0);
  std::vector<uint64_t>::const_iterator en_begin =
      addr_begin + number_of_address_bits_;
  std::vector<uint64_t>::const_iterator it;

  for (uint64_t sim_index = 0; sim_index < 64; ++sim_index) {
    if (!((clk_value >> sim_index) & 0x1)) {
      mask <<= 1;
      continue;
    }
    address = 0;
    it = addr_begin;

    do {
      address <<= 1;
      address |= ((*it & mask) >> sim_index) & 1;
    } while (it++ != (addr_begin + number_of_address_bits_ - 1));
    std::vector<uint64_t> data = cmp->Read(address);

    // if (sim_index == 0) {
    //   bool any_enable = false;
    //   for (uint64_t e = 0; e < number_of_enable_bits_; ++e)
    //     any_enable |= (en_begin[e] & 1) != 0;
    //   if (any_enable) {
    //     uint64_t value0 = 0;
    //     for (size_t bit = 0; bit < data.size(); ++bit)
    //       value0 |= ((data[bit] & 1ULL) << bit);
    //     std::cout << "READ ENABLE:  0x" << std::hex
    //               << std::setw(8) << std::setfill('0') << address
    //               << " -> 0x"
    //               << std::setw(8) << std::setfill('0') << value0
    //               << std::endl;
    //   }
    // }

    for (uint64_t bit_index = 0; bit_index < number_of_data_bits_;
         ++bit_index) {
      enable_value =
          en_begin[responsible_enable_bits_per_data_bit_[bit_index]] & mask;
      // *(read_begin + bit_index) &= ~enable_value;
      // *(read_begin + bit_index) |=
      //     data[bit_index] & enable_value;
      read_begin[bit_index] = (~enable_value & *(read_begin + bit_index)) | (enable_value & data[bit_index]);
    }

    mask <<= 1;
  }
}

void PortGroup::ReadWithoutEnable(uint64_t clk_value,
    const std::vector<uint64_t>::const_iterator& addr_begin,
    std::vector<uint64_t>::iterator& read_begin,
    CompactMemoryTree* cmp) const {
  uint64_t address;
  uint64_t mask = 1;
  std::vector<uint64_t> bitsliced_data_to_read(number_of_data_bits_, 0);
  std::vector<uint64_t>::const_iterator it;

  for (uint64_t sim_index = 0; sim_index < 64; ++sim_index) {
    if (!((clk_value >> sim_index) & 0x1)) {
      mask <<= 1;
      continue;
    }
    address = 0;
    it = addr_begin;

    do {
      address <<= 1;
      address |= ((*it & mask) >> sim_index) & 1;
    } while (it++ != (addr_begin + number_of_address_bits_ - 1));
    std::vector<uint64_t> data = cmp->Read(address);

    // if (sim_index == 0) {
    //   uint64_t value0 = 0;
    //   for (size_t bit = 0; bit < data.size(); ++bit)
    //     value0 |= ((data[bit] & 1ULL) << bit);
    //   std::cout << "READ:         0x" << std::hex
    //             << std::setw(8) << std::setfill('0') << address
    //             << " -> 0x"
    //             << std::setw(8) << std::setfill('0') << value0
    //             << std::endl;
    // }

    for (uint64_t bit_index = 0; bit_index < number_of_data_bits_;
         ++bit_index) {
      *(read_begin + bit_index) &= ~mask;
      *(read_begin + bit_index) |= data[bit_index] & mask;
    }

    mask <<= 1;
  }
}

  void PortGroup::WriteWithEnable(uint64_t clk_value,
                                  const std::vector<uint64_t>::const_iterator &addr_begin,
                                  CompactMemoryTree *cmp)
  {
    uint64_t address, enable_value;
    uint64_t mask = 1;
    std::vector<uint64_t>::const_iterator data_begin =
        addr_begin + number_of_address_bits_;
    std::vector<uint64_t>::const_iterator en_begin =
        data_begin + number_of_data_bits_;
    std::vector<uint64_t>::const_iterator it;

    for (uint64_t sim_index = 0; sim_index < 64; ++sim_index)
    {
      if (!((clk_value >> sim_index) & 0x1))
      {
        mask <<= 1;
        continue;
      }
      address = 0;
      it = addr_begin;

      do
      {
        address <<= 1;
        address |= ((*it & mask) >> sim_index) & 1;
      } while (it++ != (addr_begin + number_of_address_bits_ - 1));
      std::vector<uint64_t> data = cmp->Read(address);

      for (uint64_t bit_index = 0; bit_index < number_of_data_bits_;
           ++bit_index)
      {
        enable_value =
            *(en_begin + responsible_enable_bits_per_data_bit_[bit_index]) & mask;
        data[bit_index] &= ~enable_value;
        data[bit_index] |=
            *(data_begin + bit_index) & enable_value;
      }
      cmp->Write(address, data);

      // if (sim_index == 0) {
      //   bool any_enable = false;
      //   for (uint64_t e = 0; e < number_of_enable_bits_; ++e)
      //     any_enable |= (en_begin[e] & 1) != 0;
      //   if (any_enable) {
      //     uint64_t value0 = 0;
      //     for (size_t bit = 0; bit < data.size(); ++bit)
      //       value0 |= ((data[bit] & 1ULL) << bit);
      //     std::cout << "WRITE ENABLE: 0x" << std::hex
      //               << std::setw(8) << std::setfill('0') << address
      //               << " <- 0x"
      //               << std::setw(8) << std::setfill('0') << value0
      //               << std::endl;
      //   }
      // }

      mask <<= 1;
    }
  }

  void PortGroup::WriteWithoutEnable(uint64_t clk_value,
                                     const std::vector<uint64_t>::const_iterator &addr_begin,
                                     CompactMemoryTree *cmp)
  {
    uint64_t address;
    uint64_t mask = 1;
    std::vector<uint64_t>::const_iterator data_begin =
        addr_begin + number_of_address_bits_;
    std::vector<uint64_t>::const_iterator it;

    for (uint64_t sim_index = 0; sim_index < 64; ++sim_index)
    {
      if (!((clk_value >> sim_index) & 0x1))
      {
        mask <<= 1;
        continue;
      }
      address = 0;
      it = addr_begin;

      do
      {
        address <<= 1;
        address |= ((*it & mask) >> sim_index) & 1;
      } while (it++ != (addr_begin + number_of_address_bits_ - 1));
      std::vector<uint64_t> data = cmp->Read(address);

      for (uint64_t bit_index = 0; bit_index < number_of_data_bits_;
           ++bit_index)
      {
        data[bit_index] &= ~mask;
        data[bit_index] |= *(data_begin + bit_index) & mask;
      }
      cmp->Write(address, data);

      // if (sim_index == 0) {
      //   uint64_t value0 = 0;
      //   for (size_t bit = 0; bit < data.size(); ++bit)
      //     value0 |= ((data[bit] & 1ULL) << bit);
      //   std::cout << "WRITE:        0x" << std::hex
      //             << std::setw(8) << std::setfill('0') << address
      //             << " <- 0x"
      //             << std::setw(8) << std::setfill('0') << value0
      //             << std::endl;
      // }

      mask <<= 1;
    }
  }

  bool PortGroup::IsWriteMode() const { return write_mode_; }

  bool PortGroup::IsTransparent() const { return transparency_; }

  uint64_t PortGroup::GetNumberOfPorts() const { return number_of_ports_; }

  uint64_t PortGroup::GetNumberOfEnableBits() const
  {
    return number_of_enable_bits_;
  }

  Memory::Memory(
      uint64_t number_of_address_bits, uint64_t number_of_data_bits,
      std::vector<std::tuple<uint64_t, uint64_t, bool, bool>> &group_config,
      std::vector<vlog_bit_t> &initial_data_bits,
      uint64_t randomness_address, uint64_t group_input_start, uint64_t group_input_end,
      bool is_using_randomness, bool is_using_group_input)
      : number_of_address_bits_(number_of_address_bits),
        number_of_data_bits_(number_of_data_bits),
        initial_data_bits_(initial_data_bits)
  {

    cmt_ = new CompactMemoryTree(number_of_address_bits, number_of_data_bits, randomness_address, group_input_start, group_input_end, is_using_randomness, is_using_group_input);
    uint64_t number_of_output_bits = 0;
    for (uint64_t index = 0; index < group_config.size(); ++index)
    {
      groups_.emplace_back(number_of_address_bits, number_of_data_bits,
                           group_config[index]);

      if (!groups_.back().IsWriteMode())
      {
        number_of_output_bits += number_of_data_bits_ * (std::get<0>(group_config[index]));
      }
    }

    bitsliced_data_to_read_.resize(number_of_output_bits);
    Reset();
  }

  Memory::~Memory()
  {
    // Causes Segfault
    // delete cmt_;
    // free(cmt_);
  }

  void Memory::set_input_values(std::vector<uint64_t> input_values) {
    cmt_->input_values.clear();
    std::copy(input_values.begin(), input_values.end(), std::back_inserter(cmt_->input_values));
  }

  void Memory::set_prng(boost::mt19937* rng) {
    cmt_->rng_ = rng;
  }

  void Memory::Read(uint64_t clk_value, const std::vector<uint64_t> &bitsliced_inputs,
                    std::vector<uint64_t> &bitsliced_data_to_read,
                    bool transparency) const
  {
    uint64_t number_of_enable_bits, number_of_ports = groups_.size();
    uint64_t number_of_address_and_data_bits =
        number_of_address_bits_ + number_of_data_bits_;
    std::vector<uint64_t>::const_iterator addr_begin = bitsliced_inputs.begin();
    std::vector<uint64_t>::iterator read_begin = bitsliced_data_to_read.begin();

    for (const PortGroup &group : groups_)
    {
      number_of_enable_bits = group.GetNumberOfEnableBits();
      number_of_ports = group.GetNumberOfPorts();

      if (group.IsWriteMode())
      {
        addr_begin += (number_of_address_and_data_bits + number_of_enable_bits) *
                      number_of_ports;
      }
      else
      {
        if (group.IsTransparent() ^ !transparency)
        {
          for (uint64_t port_index = 0; port_index < number_of_ports;
               ++port_index)
          {
            if (number_of_enable_bits)
            {
              group.ReadWithEnable(clk_value, addr_begin, read_begin, cmt_);
            }
            else
            {
              group.ReadWithoutEnable(clk_value, addr_begin, read_begin, cmt_);
            }
            addr_begin += number_of_address_bits_ + number_of_enable_bits;
            read_begin += number_of_data_bits_;
          }
        }
        else
        {
          addr_begin +=
              (number_of_address_bits_ + number_of_enable_bits) * number_of_ports;
          read_begin += number_of_data_bits_ * number_of_ports;
        }
      }
    }
  }

  void Memory::Write(uint64_t clk_value,
                     const std::vector<uint64_t> &bitsliced_inputs,
                     bool transparency)
  {
    uint64_t number_of_enable_bits, number_of_ports = groups_.size();
    uint64_t number_of_address_and_data_bits =
        number_of_address_bits_ + number_of_data_bits_;
    std::vector<uint64_t>::const_iterator addr_begin = bitsliced_inputs.begin();

    for (PortGroup &group : groups_)
    {
      number_of_enable_bits = group.GetNumberOfEnableBits();
      number_of_ports = group.GetNumberOfPorts();

      if (group.IsWriteMode())
      {
        if (group.IsTransparent() ^ !transparency)
        {
          for (uint64_t port_index = 0; port_index < number_of_ports;
               ++port_index)
          {
            if (number_of_enable_bits)
            {
              group.WriteWithEnable(clk_value, addr_begin, cmt_);
            }
            else
            {
              group.WriteWithoutEnable(clk_value, addr_begin, cmt_);
            }
            addr_begin += number_of_address_and_data_bits + number_of_enable_bits;
          }
        }
        else
        {
          addr_begin +=
              (number_of_address_and_data_bits + number_of_enable_bits) *
              number_of_ports;
        }
      }
      else
      {
        addr_begin +=
            (number_of_address_bits_ + number_of_enable_bits) * number_of_ports;
      }
    }
  }

  void Memory::Reset()
  {
    cmt_->memory_node_->~MemoryNode();
    cmt_->memory_node_ = new MemoryNode();
    uint64_t offset = 0;//0x40000;
    uint64_t high_address = (initial_data_bits_.size() / number_of_data_bits_);
    assert(std::log2(high_address) <= number_of_address_bits_ && "Failed to initialise memory: Initial Data does not fit in defined address space!");
    std::vector<vlog_bit_t>::iterator it = initial_data_bits_.begin();
    high_address += offset;
    for (uint64_t address = offset; address < high_address; ++address)
    {
      std::vector<uint64_t> data;
      for (uint64_t bit_index = 0; bit_index < number_of_data_bits_; ++bit_index)
      {
        uint64_t value = *it++ == vlog_bit_t::one ? UINT64_MAX : 0;
        data.push_back(value);
      }
      std::reverse(data.begin(), data.end());
      cmt_->Write(address, data);
    }
  }

  std::vector<uint64_t> Memory::Evaluate(uint64_t clk_value,
                                         const std::vector<uint64_t> &bitsliced_inputs)
  {
    // The clk_value is required to support clk_gating.
    Read(clk_value, bitsliced_inputs, bitsliced_data_to_read_, false);
    Write(clk_value, bitsliced_inputs, true);
    Read(clk_value, bitsliced_inputs, bitsliced_data_to_read_, true);
    Write(clk_value, bitsliced_inputs, false);
    return bitsliced_data_to_read_;
  }

  CompactMemoryTree::CompactMemoryTree(uint64_t number_of_address_bits, uint64_t number_of_data_bits,
                                       uint64_t randomness_address, uint64_t group_input_start, uint64_t group_input_end,
                                       bool is_using_randomness, bool is_using_group_input):
        distribution(0, std::numeric_limits<uint64_t>::max())
  {
    number_of_address_bits_ = number_of_address_bits;
    number_of_data_bits_ = number_of_data_bits;
    // We shift the following addresses by 2, since we use every address in our local data structure.
    randomness_address_ = randomness_address>>2;
    is_using_randomness_ = is_using_randomness;
    is_using_group_input_ = is_using_group_input;
    group_input_start_ = group_input_start>>2;
    group_input_end_ = group_input_end>>2;
    memory_node_ = new MemoryNode();
    default_return_.resize(number_of_data_bits, 0);
  }

  CompactMemoryTree::~CompactMemoryTree()
  {
    // delete memory_node_;
  }

  void CompactMemoryTree::Write(uint64_t address, std::vector<uint64_t> data)
  {
    assert(data.size() == number_of_data_bits_ && "The data vector has to be the size of the used ram module!");
    MemoryNode *node = memory_node_;

    for (uint64_t i = 1; i <= number_of_address_bits_; ++i)
    {
      uint64_t address_bit = ((address >> (number_of_address_bits_ - i)) & 0x1);
      MemoryNode *next_node = node->GetNode(address_bit);
      if (next_node == nullptr)
      {
        node->Append(address_bit);
        next_node = node->GetNode(address_bit);
      }
      node = next_node;
    }
    node->data = std::vector<uint64_t>();
    node->data.reserve(data.size());
    std::copy(data.begin(), data.end(), std::back_inserter(node->data));
  }

  std::vector<uint64_t> CompactMemoryTree::Read(uint64_t address) const
  {
    MemoryNode *node = memory_node_;
    std::vector<uint64_t> output_vector;
    output_vector.reserve(number_of_data_bits_);
    if (is_using_randomness_ && address == randomness_address_) {
      for (uint64_t i = 0 ; i < number_of_data_bits_ ; ++i) {
        uint64_t r = distribution(*rng_);
        output_vector.push_back(r);
      }
    } else if (is_using_group_input_ && group_input_start_ <= address && address < group_input_end_ ) {
      uint64_t offset = (group_input_end_ - address)*number_of_data_bits_;
      for (uint64_t i = 1 ; i <= number_of_data_bits_ ; ++i) {
        uint64_t group_value = input_values[offset - i];
        output_vector.push_back(group_value);
      }
    } else {
      for (uint64_t i = 1; i <= number_of_address_bits_ && node != nullptr; ++i)
      {
        uint64_t address_bit = (address >> (number_of_address_bits_ - i) & 0x1);
        MemoryNode *next_node = node->GetNode(address_bit);
        node = next_node;
      }
      const std::vector<uint64_t>* source_vec;
      if (node == nullptr)
        source_vec = &default_return_;
      else
        source_vec = &(node->data);
      std::copy(source_vec->begin(), source_vec->end(), std::back_inserter(output_vector));
    }
    return output_vector;
  }

  MemoryNode::MemoryNode()
  {
    children[0] = nullptr;
    children[1] = nullptr;
  }

  MemoryNode::~MemoryNode()
  {
    if (children[0] != nullptr) {
      children[0]->~MemoryNode();
      children[0] = nullptr;
    }

    if (children[1] != nullptr) {
      children[1]->~MemoryNode();
      children[1] = nullptr;
    }

    data.clear();
  }

  void MemoryNode::Append(bool is_node_one)
  {
    MemoryNode *node = new MemoryNode();

    children[is_node_one] = node;
  }

  MemoryNode *MemoryNode::GetNode(bool select_node_one)
  {
    return children[select_node_one];
  }
}
