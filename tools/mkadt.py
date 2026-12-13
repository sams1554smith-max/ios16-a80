#!/usr/bin/env python3
"""
mkadt.py - Apple Device Tree (ADT) generator for Qualcomm sdmmagpie (Galaxy A80)
Based on ios-sweet mkadt.py

Generates ADT from Linux DTB for iOS 16 (XNU 8796) boot.
"""

import struct
import sys
import os

# ADT format constants
ADT_MAGIC = 0x41445400  # "ADT\0"
ADT_VERSION = 1

# ADT node types
ADT_NODE = 0x00000001
ADT_PROP = 0x00000002

# Property types
ADT_PROP_STRING = 0x00000001
ADT_PROP_DATA = 0x00000002
ADT_PROP_U32 = 0x00000003
ADT_PROP_U64 = 0x00000004

class ADTBuilder:
    def __init__(self):
        self.nodes = []
        self.strings = {}
        self.string_data = b''
        self.next_string_off = 0

    def add_string(self, s):
        if s not in self.strings:
            self.strings[s] = self.next_string_off
            self.string_data += s.encode('utf-8') + b'\x00'
            self.next_string_off += len(s) + 1
        return self.strings[s]

    def new_node(self, name, parent_idx=-1):
        idx = len(self.nodes)
        self.nodes.append({
            'name': name,
            'name_off': self.add_string(name),
            'parent': parent_idx,
            'children': [],
            'props': []
        })
        if parent_idx >= 0:
            self.nodes[parent_idx]['children'].append(idx)
        return idx

    def add_prop(self, node_idx, name, value, prop_type=ADT_PROP_DATA):
        name_off = self.add_string(name)
        self.nodes[node_idx]['props'].append({
            'name_off': name_off,
            'value': value,
            'type': prop_type
        })

    def add_prop_u32(self, node_idx, name, value):
        self.add_prop(node_idx, name, struct.pack('>I', value), ADT_PROP_U32)

    def add_prop_u64(self, node_idx, name, value):
        self.add_prop(node_idx, name, struct.pack('>Q', value), ADT_PROP_U64)

    def add_prop_string(self, node_idx, name, value):
        self.add_prop(node_idx, name, value.encode('utf-8') + b'\x00', ADT_PROP_STRING)

    def add_prop_data(self, node_idx, name, data):
        self.add_prop(node_idx, name, data, ADT_PROP_DATA)

    def build(self):
        """Serialize ADT to bytes"""
        # Calculate sizes
        node_count = len(self.nodes)
        prop_count = sum(len(n['props']) for n in self.nodes)

        # Header: magic, version, node_count, prop_count, string_table_size, ...
        header = struct.pack('>IIIII',
            ADT_MAGIC, ADT_VERSION, node_count, prop_count, len(self.string_data))

        # Node table
        node_table = b''
        for i, node in enumerate(self.nodes):
            parent = node['parent'] if node['parent'] >= 0 else 0xFFFFFFFF
            first_child = node['children'][0] if node['children'] else 0xFFFFFFFF
            next_sibling = 0xFFFFFFFF  # Would need sibling tracking
            prop_idx = 0  # Would need prop indexing

            node_table += struct.pack('>IIIII',
                node['name_off'],
                parent,
                first_child,
                next_sibling,
                len(node['props']))

        # Property table
        prop_table = b''
        prop_data = b''
        for node in self.nodes:
            for prop in node['props']:
                data_off = len(prop_data)
                prop_data += prop['value']
                # Align to 4 bytes
                prop_data += b'\x00' * ((4 - len(prop['value']) % 4) % 4)
                prop_table += struct.pack('>III',
                    prop['name_off'],
                    prop['type'],
                    data_off)

        # String table
        string_table = self.string_data
        string_table += b'\x00' * ((4 - len(string_table) % 4) % 4)

        return header + node_table + prop_table + prop_data + string_table


def create_adt_for_sdmmagpie():
    """Create ADT for Qualcomm sdmmagpie (Galaxy A80)"""
    adt = ADTBuilder()

    # Root node
    root = adt.new_node('/')
    adt.add_prop_string(root, 'compatible', 'qualcomm,sdmmagpie')
    adt.add_prop_string(root, 'model', 'Samsung Galaxy A80 (SM-A805F)')
    adt.add_prop_u32(root, '#address-cells', 2)
    adt.add_prop_u32(root, '#size-cells', 2)

    # Chosen node
    chosen = adt.new_node('chosen', root)
    adt.add_prop_string(chosen, 'bootargs',
        'rd=md0 debug=0x144 kextlog=0xfff cpus=1 amfi=0 sandbox=0 '
        'kcsuffix=development serial=3 boot-uuid=00000000-0000-0000-0000-000000000000 '
        'boot-sig=0x0 dtb=qualcomm,sdmmagpie')

    # Memory node
    memory = adt.new_node('memory@40000000', root)
    adt.add_prop_string(memory, 'device_type', 'memory')
    adt.add_prop_data(memory, 'reg', struct.pack('>QQQQ', 0x00000000, 0x40000000, 0x00000000, 0x80000000))  # 2GB at 0x40000000

    # CPUs
    cpus = adt.new_node('cpus', root)
    adt.add_prop_u32(cpus, '#address-cells', 2)
    adt.add_prop_u32(cpus, '#size-cells', 0)

    # CPU cores (8 cores: 2x Kryo 470 Gold + 6x Kryo 470 Silver)
    cpu_regs = [0x000, 0x100, 0x200, 0x300, 0x400, 0x500, 0x600, 0x700]
    for i, reg in enumerate(cpu_regs):
        cpu = adt.new_node(f'cpu@{reg:x}', cpus)
        adt.add_prop_string(cpu, 'compatible', 'arm,armv8')
        adt.add_prop_data(cpu, 'reg', struct.pack('>QQ', reg, 0))
        adt.add_prop_string(cpu, 'enable-method', 'psci')

    # Interrupt controller (GICv3)
    gic = adt.new_node('interrupt-controller@17a00000', root)
    adt.add_prop_string(gic, 'compatible', 'arm,gic-v3')
    adt.add_prop_data(gic, 'reg', struct.pack('>QQQQ', 0x00000001, 0x7a00000, 0x00000000, 0x10000))  # GICD
    adt.add_prop_data(gic, 'reg', struct.pack('>QQQQ', 0x00000001, 0x7a60000, 0x00000000, 0x100000)) # GICR
    adt.add_prop_u32(gic, '#interrupt-cells', 3)
    adt.add_prop_string(gic, 'interrupt-controller', '')

    # Timer (ARMv8 generic timer)
    timer = adt.new_node('timer', root)
    adt.add_prop_string(timer, 'compatible', 'arm,armv8-timer')
    adt.add_prop_data(timer, 'interrupts', struct.pack('>III', 1, 13, 0xF04))  # PPI 13, 14, 11, 10
    adt.add_prop_u32(timer, 'clock-frequency', 19200000)  # 19.2 MHz

    # Platform timer (QCOM)
    qcom_timer = adt.new_node('timer@17c20000', root)
    adt.add_prop_string(qcom_timer, 'compatible', 'arm,armv7-timer-mem')
    adt.add_prop_data(qcom_timer, 'reg', struct.pack('>QQQQ', 0x00000001, 0x7c20000, 0x00000000, 0x1000))
    adt.add_prop_u32(qcom_timer, 'clock-frequency', 19200000)

    # GCC (Global Clock Controller)
    gcc = adt.new_node('qcom,gcc@100000', root)
    adt.add_prop_string(gcc, 'compatible', 'qcom,gcc-sdmmagpie')
    adt.add_prop_data(gcc, 'reg', struct.pack('>QQQQ', 0x00000000, 0x100000, 0x00000000, 0x1f0000))
    adt.add_prop_string(gcc, 'syscon', '')

    # Display controller (MDSS/SDE)
    mdp = adt.new_node('qcom,mdss_mdp@ae00000', root)
    adt.add_prop_string(mdp, 'compatible', 'qcom,sde-kms')
    adt.add_prop_data(mdp, 'reg', struct.pack('>QQQQ', 0x00000000, 0xae00000, 0x00000000, 0x84208))
    adt.add_prop_data(mdp, 'reg', struct.pack('>QQQQ', 0x00000000, 0xaeb0000, 0x00000000, 0x2008))
    adt.add_prop_data(mdp, 'reg', struct.pack('>QQQQ', 0x00000000, 0xaeac000, 0x00000000, 0x214))
    adt.add_prop_data(mdp, 'interrupts', struct.pack('>I', 0x53))  # IRQ 83
    adt.add_prop_string(mdp, 'interrupt-parent', 'interrupt-controller@17a00000')

    # DSI Display
    dsi0 = adt.new_node('qcom,mdss_dsi0@ae90000', root)
    adt.add_prop_string(dsi0, 'compatible', 'qcom,mdss-dsi')
    adt.add_prop_data(dsi0, 'reg', struct.pack('>QQQQ', 0x00000000, 0xae90000, 0x00000000, 0x10000))
    adt.add_prop_data(dsi0, 'interrupts', struct.pack('>I', 0x54))  # IRQ 84

    # UFS Controller
    ufshc = adt.new_node('ufshc@1d84000', root)
    adt.add_prop_string(ufshc, 'compatible', 'qcom,ufshc')
    adt.add_prop_data(ufshc, 'reg', struct.pack('>QQQQ', 0x00000001, 0xd840000, 0x00000000, 0x3000))
    adt.add_prop_data(ufshc, 'reg', struct.pack('>QQQQ', 0x00000001, 0xd900000, 0x00000000, 0x8000))
    adt.add_prop_data(ufshc, 'interrupts', struct.pack('>I', 0x109))  # IRQ 265
    adt.add_prop_string(ufshc, 'interrupt-parent', 'interrupt-controller@17a00000')

    # USB (DWC3)
    usb = adt.new_node('dwc3@a600000', root)
    adt.add_prop_string(usb, 'compatible', 'snps,dwc3')
    adt.add_prop_data(usb, 'reg', struct.pack('>QQQQ', 0x00000000, 0xa600000, 0x00000000, 0x10000))
    adt.add_prop_data(usb, 'interrupts', struct.pack('>I', 0x10a))  # IRQ 266
    adt.add_prop_string(usb, 'interrupt-parent', 'interrupt-controller@17a00000')

    # SPMI / PMIC (PM6150)
    spmi = adt.new_node('qcom,spmi@c440000', root)
    adt.add_prop_string(spmi, 'compatible', 'qcom,spmi')
    adt.add_prop_data(spmi, 'reg', struct.pack('>QQQQ', 0x00000000, 0xc440000, 0x00000000, 0x10000))

    pm6150 = adt.new_node('pm6150@0', spmi)
    adt.add_prop_string(pm6150, 'compatible', 'qcom,pm6150')

    # I2C buses (multiple QUP I2C controllers)
    i2c_bases = [0x880000, 0x884000, 0x888000, 0x88c000, 0x890000,
                 0xa80000, 0xa84000, 0xa88000, 0xa8c000, 0xa90000, 0xa94000]
    for i, base in enumerate(i2c_bases):
        i2c = adt.new_node(f'i2c@{base:x}', root)
        adt.add_prop_string(i2c, 'compatible', 'qcom,i2c-geni')
        adt.add_prop_data(i2c, 'reg', struct.pack('>QQQQ', 0x00000000, base, 0x00000000, 0x4000))
        adt.add_prop_data(i2c, 'interrupts', struct.pack('>I', 0x259 + i))  # IRQs 601+
        adt.add_prop_string(i2c, 'interrupt-parent', 'interrupt-controller@17a00000')
        adt.add_prop_u32(i2c, '#address-cells', 1)
        adt.add_prop_u32(i2c, '#size-cells', 0)

    # Touchscreen on I2C (Synaptics)
    touch = adt.new_node('touchscreen@50', root)
    adt.add_prop_string(touch, 'compatible', 'synaptics,dsx')
    adt.add_prop_data(touch, 'reg', struct.pack('>I', 0x50))
    adt.add_prop_data(touch, 'interrupts', struct.pack('>I', 0x259))  # IRQ 601
    adt.add_prop_string(touch, 'interrupt-parent', 'interrupt-controller@17a00000')

    # Watchdog
    wdt = adt.new_node('qcom,wdt@17c10000', root)
    adt.add_prop_string(wdt, 'compatible', 'qcom,msm-watchdog')
    adt.add_prop_data(wdt, 'reg', struct.pack('>QQQQ', 0x00000001, 0x7c10000, 0x00000000, 0x1000))

    # PSCI
    psci = adt.new_node('psci', root)
    adt.add_prop_string(psci, 'compatible', 'arm,psci-1.0')
    adt.add_prop_string(psci, 'method', 'hvc')

    # Reserved memory regions
    reserved = adt.new_node('reserved-memory', root)
    adt.add_prop_u32(reserved, '#address-cells', 2)
    adt.add_prop_u32(reserved, '#size-cells', 2)
    adt.add_prop_string(reserved, 'ranges', '')

    # Build and return
    return adt.build()


def main():
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <output.adt>")
        sys.exit(1)

    output = sys.argv[1]
    adt_data = create_adt_for_sdmmagpie()

    with open(output, 'wb') as f:
        f.write(adt_data)

    print(f"Generated ADT: {output} ({len(adt_data)} bytes)")

    # Verify
    magic, version, nodes, props, strsize = struct.unpack('>IIIII', adt_data[:20])
    print(f"  Magic: 0x{magic:08x}, Version: {version}")
    print(f"  Nodes: {nodes}, Properties: {props}, String table: {strsize} bytes")


if __name__ == '__main__':
    main()