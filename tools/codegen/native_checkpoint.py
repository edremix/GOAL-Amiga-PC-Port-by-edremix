"""Read a native diagnostic endpoint for bounded reference continuation.

This initializes the reference from native state; it is not an independent
execution of the prefix leading to that state. Structure sizes/version are
checked and the discarded process pointer must be null.
"""
from pathlib import Path
import ctypes as C
import struct
from verify_startup import CPU,Devices
from verify_video import NativeVideo

def load_native_checkpoint(directory):
    directory=Path(directory);data=(directory/'checkpoint.bin').read_bytes()
    magic,version,sc,sd,sv,disk=struct.unpack_from('<6I',data)
    assert magic==0x474f414c and version==1 and disk in [0,1]
    assert [sc,sd,sv]==[C.sizeof(CPU),C.sizeof(Devices),C.sizeof(NativeVideo)]
    assert len(data)==24+sc+sd+sv
    cpu=CPU.from_buffer_copy(data[24:24+sc]);dev=Devices.from_buffer_copy(data[24+sc:24+sc+sd]);video=NativeVideo.from_buffer_copy(data[24+sc+sd:])
    assert not video.pixels,'Checkpoint must not retain a process pointer'
    ram=(directory/'ram.bin').read_bytes();pixels=(directory/'pixels.rgb').read_bytes()
    assert len(ram)==0x1000000 and len(pixels)==320*256*3
    return cpu,dev,video,disk,ram,pixels
