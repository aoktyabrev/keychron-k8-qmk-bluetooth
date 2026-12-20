#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Load an ANSI K8 RGB scheme into RAM through OpenRGB 0x0D. No NV save/retry."""
import argparse
from datetime import datetime
import json
from pathlib import Path
import time

CONFIG=Path(__file__).with_suffix('.json')
DIRECT_MODE=41  # OpenRGB Direct; equals PROFILE_V2_MODE_MAX in the firmware
GROUPS={'letters','modifiers','function_keys','navigation','numbers','operators'}


def configuration(path=CONFIG):
    data=json.loads(Path(path).read_text(encoding='utf-8'))
    if (data.get('format')!=1 or data.get('protocol')!=13 or data.get('direct_mode')!=DIRECT_MODE or
        data.get('led_count')!=87 or len(data.get('layout',[]))!=87):raise ValueError('Unsupported K8 layout/format')
    if [led['index'] for led in data['layout']]!=list(range(87)):raise ValueError('LEDs must cover 0..86 exactly')
    for led in data['layout']:
        if (led['group'] not in GROUPS or not 0<=led['hid_low']<=255 or
            not 0<=led['x']<=255 or not 0<=led['y']<=255):raise ValueError('Invalid LED mapping')
    for scheme in data['schemes'].values():
        if set(scheme['colours'])!=GROUPS or not 0<=scheme['brightness_percent']<=100:raise ValueError('Invalid palette')
        for value in scheme['colours'].values():
            if len(value)!=6 or len(bytes.fromhex(value))!=3:raise ValueError('Invalid RGB colour')
    return data


def plan(data,name):
    scheme=data['schemes'][name]
    colours=[bytes.fromhex(scheme['colours'][led['group']]) for led in data['layout']]
    return colours,(scheme['brightness_percent']*255+50)//100


def report(payload):
    if not 1<=len(payload)<=64:raise ValueError('Invalid RAW payload length')
    return b'\0'+bytes(payload)+bytes(64-len(payload))


class Raw:
    def __init__(self,device,emit,timeout=2000):self.device=device;self.emit=emit;self.timeout=timeout;self.sequence=0
    def write(self,payload,reply=True):
        frame=report(payload);self.sequence+=1;sequence=self.sequence;start=time.perf_counter_ns()
        self.emit(dict(record='write_attempt',sequence=sequence,opcode=payload[0],perf_counter_ns=start,payload=frame.hex()))
        count=self.device.write(frame)
        self.emit(dict(record='write_result',sequence=sequence,api_result=count,perf_counter_ns=time.perf_counter_ns()))
        if count not in (64,65):raise RuntimeError('Short HID write; stopped without retry')
        if not reply:return None
        response=bytes(self.device.read(64,self.timeout));end=time.perf_counter_ns()
        if len(response)==65 and response[0]==0:response=response[1:]
        self.emit(dict(record='read_result',sequence=sequence,perf_counter_ns=end,latency_ms=(end-start)/1e6,payload=response.hex()))
        if not response:raise TimeoutError('RAW response timeout; stopped without retry/reconnect')
        if len(response)!=64 or response[0]!=payload[0] or response[63]!=100 or response[62]==25:
            raise RuntimeError('Unexpected/failed RAW response; close OpenRGB before running this tool')
        return response
    def leds(self):
        result=[]
        for first in range(0,87,8):
            count=min(8,87-first);response=self.write(bytes((5,first,count)))
            for i in range(count):
                pos=1+7*i
                result.append(dict(index=first+i,x=response[pos],y=response[pos+1],
                                   rgb=response[pos+3:pos+6],hid_low=response[pos+6]))
        return result


def apply(device,data,name,emit,timeout=2000):
    colours,brightness=plan(data,name);raw=Raw(device,emit,timeout)
    if raw.write(b'\x01')[1]!=13:raise RuntimeError('Require OpenRGB protocol 0x0D')
    if raw.write(b'\x03')[1:3]!=bytes((87,102)):raise RuntimeError('Require ANSI K8 87 LED / 6x17')
    before=raw.leds()
    for expected,actual in zip(data['layout'],before):
        if any(expected[key]!=actual[key] for key in ('index','x','y','hid_low')):
            raise RuntimeError('Physical ANSI LED mapping differs; stopped before SET')
    mode=raw.write(b'\x04')
    # H/S and speed remain the current values. save=0 never requests EEPROM.
    response=raw.write(bytes((7,mode[3],mode[4],brightness,DIRECT_MODE,mode[2],0)))
    if response[62]!=50:raise RuntimeError('Volatile Direct mode rejected')
    current=raw.write(b'\x04')
    if current[1]!=DIRECT_MODE or current[5]!=brightness:
        raise RuntimeError('Mode/brightness not applied. Enable RGB with Fn+backlight first; no retry')
    for first in range(0,87,15):
        count=min(15,87-first);payload=bytearray((9,count))
        for i in range(first,first+count):payload.extend(bytes((i,))+colours[i])
        raw.write(payload,reply=False)
    actual=raw.leds()
    mismatch=[i for i in range(87) if actual[i]['rgb']!=colours[i]]
    final=raw.write(b'\x04')
    if mismatch or final[1]!=DIRECT_MODE or final[5]!=brightness:
        emit(dict(record='verification_failed',mismatched_leds=mismatch,mode=final[1],brightness=final[5]))
        raise RuntimeError('Device RGB buffer/mode readback mismatch; stopped without retry')
    result=dict(record='scheme_loaded',scheme=name,leds_verified=87,mismatches=0,
                brightness=brightness,brightness_percent=data['schemes'][name]['brightness_percent'],
                host_bulk_writes=6,readback='software Direct buffer; not physical PWM measurement',
                persistent_save=False,manual_save=data['schemes'][name]['manual_save'])
    emit(result);return result


def connect(backend):
    devices={d['path']:d for d in backend.enumerate(0x3434,0xFE0E)
             if (d.get('usage_page')==0xFF60 and d.get('usage')==0x61) or d.get('interface_number')==1}
    if len(devices)!=1:raise RuntimeError('Require exactly one K8 RAW HID interface; close OpenRGB')
    device=backend.device()
    try:device.open_path(next(iter(devices)))
    except Exception:device.close();raise
    return device


def main():
    data=configuration();parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--scheme',choices=sorted(data['schemes']),required=True)
    parser.add_argument('--preview',action='store_true',help='Print plan without importing HIDAPI or opening hardware')
    parser.add_argument('--output',type=Path)
    args=parser.parse_args();colours,brightness=plan(data,args.scheme)
    if args.preview:
        print(json.dumps(dict(scheme=args.scheme,brightness=brightness,leds=[dict(led,rgb=c.hex().upper()) for led,c in zip(data['layout'],colours)]),ensure_ascii=False,indent=2));return
    path=args.output or Path('results')/('scheme-'+args.scheme+'-'+datetime.now().strftime('%Y%m%d-%H%M%S-%f')+'.json')
    path.parent.mkdir(parents=True,exist_ok=True)
    events=[];device=None;outcome=dict(scheme=args.scheme,persistent_save=False,retry=False,reconnect=False,events=events)
    with path.open('x',encoding='utf-8') as stream:
        try:
            import hid
            device=connect(hid)
            outcome['result']=apply(device,data,args.scheme,events.append)
            outcome['terminal_reason']='loaded_and_verified'
        except Exception as error:
            outcome.update(terminal_reason=type(error).__name__,error=str(error));raise
        finally:
            try:
                if device is not None:device.close()
            finally:json.dump(outcome,stream,ensure_ascii=False,indent=2);stream.write('\n')
    print(f'RAM: {args.scheme}, 87/87 verified, brightness {brightness}/255. No Flash save.')
    print('Optional manual Cable save:',data['schemes'][args.scheme]['manual_save'],'; log:',path)


if __name__=='__main__':main()
