"""Optional offline checks for the Odyssey navigation event and destination groups."""

import bisect
import re
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_64
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_REG_RIP


def check_bindings(data, sections, records, owners, uses, groups):
    decoder = Cs(CS_ARCH_X86, CS_MODE_64)
    decoder.detail = True
    start, length, raw = sections[b".text"]

    def instructions(index):
        begin, end, _ = records[index]
        if not start <= begin < end <= start + length:
            raise ValueError("Unexpected UI function range")
        offset = raw + begin - start
        ops = list(decoder.disasm(data[offset:offset + end - begin], begin))
        if not ops or ops[-1].address + ops[-1].size != end:
            raise ValueError("Incomplete UI function")
        return ops

    def label(address):
        for rva, size, file_offset in sections.values():
            if rva <= address < rva + size:
                offset = file_offset + address - rva
                match = re.match(rb"([A-Za-z][A-Za-z0-9_]{1,80})\0", data[offset:offset + 82])
                return match[1].decode("ascii") if match else None
        return None

    def references(index):
        for op in instructions(index):
            if op.mnemonic != "lea":
                continue
            operand = op.operands[-1]
            if operand.type == X86_OP_MEM and operand.mem.base == X86_REG_RIP:
                yield op.address + op.size + operand.mem.disp

    summaries = []
    for group, expected_count in (("external", 52), ("access", 40)):
        # The reviewed build repeats a name twice before referring to a code entry.
        refs = list(references(owners[group]))
        if len(refs) != 3 * expected_count:
            raise ValueError(f"Review changed {group} event structure")
        actions = {}
        for left, right, entry in zip(refs[::3], refs[1::3], refs[2::3]):
            name = label(left)
            index = bisect.bisect_left(records, (entry,))
            if (left != right or not name or name in actions or index == len(records)
                    or records[index][0] != entry):
                raise ValueError(f"Unconfirmed {group} event pairing")
            actions[name] = index
        if len(set(actions.values())) != expected_count or not set(groups[group]) <= actions.keys():
            raise ValueError(f"Review changed {group} handlers")
        if group == "external":
            controls = ("SelectFilters", "ResetFilters", "ShowGalaxyMap", "ShowSystemMap", "ShowPlanetaryMap")
            shapes = {tuple(op.mnemonic for op in instructions(actions[key])) for key in controls}
            if len(shapes) != 1:
                raise ValueError("Map and filter action structures have diverged")
        summaries.append(f"{group} has {len(actions)} distinct candidate handlers")

    # Check the destination data separately. Confirm that the field builder and the
    # setter are called in sequence, without assuming the contents of nested values.
    builders = set(uses["destinationList"]) & set(uses["filtersActive"]) & set(uses["routeProgress"])
    setters = set(uses["SetDestinationData"])
    if len(builders) != 1 or len(setters) != 1:
        raise ValueError("Destination update path is ambiguous")
    builder, setter = builders.pop(), setters.pop()
    fields = [label(target) for target in references(builder)]
    if None in fields or len(fields) != 18 or len(set(fields)) != 18:
        raise ValueError("Review changed destination fields")
    updates = set()
    # Find direct calls to this specific setter, then verify the instruction
    # boundaries and the preceding call using the entire enclosing function.
    for hit in re.compile(rb"\xe8").finditer(data, raw, raw + length - 4):
        pos = hit.start()
        here = start + pos - raw
        if here + 5 + struct.unpack_from("<i", data, pos + 1)[0] != records[setter][0]:
            continue
        i = bisect.bisect_right(records, (here, 1 << 32)) - 1
        if i < 0 or here >= records[i][1]:
            continue
        previous = None
        for op in instructions(i):
            if op.mnemonic != "call":
                continue
            operand = op.operands[0]
            callee = operand.imm if operand.type == X86_OP_IMM else None
            if op.address == here and callee == records[setter][0] and previous == records[builder][0]:
                updates.add(i)
            previous = callee
    if len(updates) != 2:
        raise ValueError("Review changed SetDestinationData callers")
    for line in summaries:
        print(line)
    print("Map and filter callbacks share one instruction pattern")
    print(f"{len(updates)} SetDestinationData callers use these {len(fields)} field names")
    print(", ".join(fields))
