; MIDIREC v0.2 - record GM1 Soft Thru, save SMF0 directly to FreHD FAT
        ORG 6000h
start:
        LD (savedsp),SP
        XOR A
        LD (fileopen),A
        LD (sdactive),A
        OUT (0E8h),A
        LD A,0FFh
        OUT (0E9h),A
        LD A,6Fh
        OUT (0EAh),A
        LD HL,banner
        CALL print
        LD A,1
        LD (stage),A
        LD A,6Fh
        CALL send
        CALL recv
        LD (detail),A
        CP 6Fh
        JP NZ,bad_reply
choose:
        CALL 002Bh
        CP 1
        JP Z,exit
        AND 0DFh
        CP 81
        JP Z,exit
        CP 83
        JP Z,save_take
        CP 82
        JP NZ,choose
        LD A,2
        LD (stage),A
        LD A,6Bh
        CALL command
        LD HL,record_msg
        CALL print
record_loop:
        LD A,(3840h)
        AND 4
        JP NZ,stop_record
        LD A,6Ch
        CALL command
        LD DE,10000
beat_delay:
        LD A,(3840h)
        AND 4
        JP NZ,stop_record
        DEC DE
        LD A,D
        OR E
        JP NZ,beat_delay
        JP record_loop
stop_record:
        LD A,3
        LD (stage),A
        LD A,69h
        CALL command
save_take:
        LD A,4
        LD (stage),A
        LD A,6Dh
        CALL send
        CALL recv
        LD (remain),A
        CALL recv
        LD (remain+1),A
        CALL recv
        LD (expected+1),A
        CALL recv
        LD (expected),A
        LD HL,(remain)
        LD A,H
        OR L
        JP Z,no_take
        LD (total),HL
        LD HL,take_msg
        CALL print
take_key:
        CALL 002Bh
        CP 1
        JP Z,exit
        CP 49
        JP C,take_key
        CP 58
        JP NC,take_key
        LD (filename+7),A
        CALL put
        LD A,5
        LD (stage),A
        CALL sd_begin
        LD A,6
        CALL sd_open
        LD HL,saving_msg
        CALL print
next_block:
        LD A,6Eh
        CALL send
        LD HL,block
        LD B,16
read_block:
        CALL recv
        LD (HL),A
        INC HL
        DJNZ read_block
        CALL chunk_size
        LD (count),A
        LD A,5
        OUT (0C4h),A
        CALL sd_require
        LD A,(count)
        OUT (0C3h),A
        LD B,A
        LD HL,block
sd_write_loop:
        LD A,(HL)
        OUT (0C2h),A
        INC HL
        DJNZ sd_write_loop
        CALL sd_require
        CALL subtract_chunk
        JP NZ,next_block
        CALL sd_close
        LD A,6
        LD (stage),A
        LD HL,verify_msg
        CALL print
        LD A,1
        CALL sd_open
        LD HL,(total)
        LD DE,(sdsize)
        OR A
        SBC HL,DE
        JP NZ,crc_error
        LD HL,(sdsize+2)
        LD A,H
        OR L
        JP NZ,crc_error
        LD HL,(total)
        LD (remain),HL
        LD HL,0FFFFh
        LD (crc),HL
verify_block:
        CALL chunk_size
        LD (count),A
        OUT (0C3h),A
        LD A,4
        OUT (0C4h),A
        CALL sd_require
        AND 8
        JP Z,crc_error
        IN A,(0C3h)
        LD B,A
        LD A,(count)
        CP B
        JP NZ,crc_error
        LD HL,block
sd_read_loop:
        IN A,(0C2h)
        LD (HL),A
        INC HL
        DJNZ sd_read_loop
        LD HL,block
        LD A,(count)
        LD B,A
verify_bytes:
        LD A,(HL)
        PUSH HL
        PUSH BC
        CALL crc_byte
        POP BC
        POP HL
        INC HL
        DJNZ verify_bytes
        CALL subtract_chunk
        JP NZ,verify_block
        CALL sd_close
        LD HL,(crc)
        LD DE,(expected)
        OR A
        SBC HL,DE
        JP NZ,crc_error
        CALL sd_restore
        LD HL,done_msg
        CALL print
        LD HL,filename+1
        CALL print
        LD A,13
        CALL put
        JP exit
chunk_size:
        LD HL,(remain)
        LD A,H
        OR A
        JP NZ,full_chunk
        LD A,L
        CP 16
        RET C
full_chunk:
        LD A,16
        RET
subtract_chunk:
        LD A,(count)
        LD E,A
        LD D,0
        LD HL,(remain)
        OR A
        SBC HL,DE
        LD (remain),HL
        LD A,H
        OR L
        RET
sd_begin:
        IN A,(0FFh)
        LD (sdport),A
        OR 10h
        OUT (0ECh),A
        LD A,1
        LD (sdactive),A
        XOR A
        OUT (0C4h),A
        CALL sd_require
        AND 8
        JP Z,sd_protocol
        IN A,(0C3h)
        CP 6
        JP NZ,sd_protocol
        LD B,6
sd_version:
        IN A,(0C2h)
        DJNZ sd_version
        RET
sd_open:
        LD (filename),A
        LD A,13
        OUT (0C3h),A
        LD A,3
        OUT (0C4h),A
        CALL sd_require
        LD HL,filename
        LD B,13
sd_open_send:
        LD A,(HL)
        OUT (0C2h),A
        INC HL
        DJNZ sd_open_send
        CALL sd_wait
        JP C,sd_open_failed
        LD A,1
        LD (fileopen),A
        IN A,(0CFh)
        AND 8
        JP Z,sd_protocol
        IN A,(0C3h)
        CP 4
        JP Z,sd_size_ok
        CP 8
        JP NZ,sd_protocol
sd_size_ok:
        LD B,A
        LD HL,sdsize
sd_size_read:
        IN A,(0C2h)
        LD (HL),A
        INC HL
        DJNZ sd_size_read
        RET
sd_open_failed:
        LD (detail),A
        CP 8
        JP NZ,sd_error
        CALL sd_restore
        LD HL,exists_msg
        CALL print
        JP exit
sd_close:
        LD A,6
        OUT (0C4h),A
        CALL sd_require
        XOR A
        LD (fileopen),A
        RET
sd_wait:
        PUSH BC
        LD BC,0
sd_wait_loop:
        IN A,(0CFh)
        CP 255
        JP Z,sd_timeout
        BIT 7,A
        JP Z,sd_ready
        DEC BC
        LD A,B
        OR C
        JP NZ,sd_wait_loop
sd_timeout:
        POP BC
        LD A,255
        LD A,254
        CP 255
        LD A,255
        RET
sd_ready:
        POP BC
        BIT 0,A
        JP NZ,sd_device_error
        OR A
        RET
sd_device_error:
        IN A,(0C5h)
        LD B,A
        LD A,0
        CP 1
        LD A,B
        RET
sd_require:
        CALL sd_wait
        RET NC
sd_error:
        LD (detail),A
        LD A,5
        JP reason_error
sd_protocol:
        LD A,254
        JP sd_error
sd_restore:
        LD A,(sdactive)
        OR A
        RET Z
        LD A,(sdport)
        OUT (0ECh),A
        XOR A
        LD (sdactive),A
        RET
sd_cleanup:
        LD A,(fileopen)
        OR A
        JP Z,sd_restore
        LD A,6
        OUT (0C4h),A
        CALL sd_wait
        XOR A
        LD (fileopen),A
        JP sd_restore
no_take:
        LD HL,no_msg
        CALL print
        JP exit
crc_error:
        CALL sd_cleanup
        LD HL,crc_msg
        CALL print
        JP exit
command:
        CALL send
        CALL recv
        LD (detail),A
        CP 6
        JP NZ,bad_reply
        RET
crc_byte:
        LD HL,(crc)
        XOR H
        LD H,A
        LD B,8
crc_loop:
        ADD HL,HL
        JP NC,crc_next
        LD A,H
        XOR 10h
        LD H,A
        LD A,L
        XOR 21h
        LD L,A
crc_next:
        DJNZ crc_loop
        LD (crc),HL
        RET
hex:
        PUSH AF
        SRL A
        SRL A
        SRL A
        SRL A
        CALL nibble
        POP AF
        AND 15
nibble:
        CP 10
        JR C,digit
        ADD A,7
digit:
        ADD A,48
        JP put
put:
        PUSH AF
        PUSH BC
        PUSH DE
        PUSH HL
        CALL 0033h
        POP HL
        POP DE
        POP BC
        POP AF
        RET
print:
        LD A,(HL)
        OR A
        RET Z
        CALL put
        INC HL
        JR print
send:
        PUSH BC
        PUSH DE
        LD C,A
        LD DE,0
tx_wait:
        IN A,(0EAh)
        BIT 6,A
        JP NZ,tx_ready
        DEC DE
        LD A,D
        OR E
        JP NZ,tx_wait
        LD A,1
        JP reason_error
tx_ready:
        LD A,C
        OUT (0EBh),A
        POP DE
        POP BC
        RET
recv:
        PUSH BC
        PUSH DE
        LD DE,0
rx_wait:
        IN A,(0EAh)
        BIT 7,A
        JP NZ,rx_ready
        DEC DE
        LD A,D
        OR E
        JP NZ,rx_wait
        LD A,2
        JP reason_error
rx_ready:
        LD (detail),A
        AND 38h
        JP Z,rx_ok
        LD A,3
        JP reason_error
rx_ok:
        IN A,(0EBh)
        POP DE
        POP BC
        RET

bad_reply:
        LD A,4
reason_error:
        LD (reason),A
        LD SP,(savedsp)
        CALL sd_cleanup
error_print:
        LD HL,error_msg
        CALL print
        LD A,(stage)
        CALL hex
        LD HL,reason_msg
        CALL print
        LD A,(reason)
        CALL hex
        LD HL,detail_msg
        CALL print
        LD A,(detail)
        CALL hex
        LD HL,retry_msg
        CALL print
exit:
        LD SP,(savedsp)
        JP 402Dh
savedsp: DW 0
fileopen: DB 0
sdactive: DB 0
sdport: DB 0
total: DW 0
sdsize: DB 0,0,0,0,0,0,0,0
stage: DB 0
reason: DB 0
detail: DB 0
remain: DW 0
expected: DW 0
crc: DW 0
count: DB 0
filename: DB 6,47,84,65,75,69,48,49,46,77,73,68,0
banner: DB 13,77,73,68,73,82,69,67,32,86,48,46,50,32,45,32,70,82,69,72,68,32,83,68,32,71,77,49,32,82,69,67,79,82,68,69,82,13,82,61,82,69,67,79,82,68,32,40,82,69,80,76,65,67,69,83,32,82,65,77,32,84,65,75,69,41,32,83,61,83,65,86,69,32,76,65,83,84,32,81,61,81,85,73,84,13,0
record_msg: DB 13,82,69,67,79,82,68,73,78,71,32,45,32,83,69,76,69,67,84,32,80,65,84,67,72,32,84,72,69,78,32,80,76,65,89,13,66,82,69,65,75,32,84,79,32,83,84,79,80,32,65,78,68,32,83,65,86,69,13,0
take_msg: DB 13,83,68,32,82,79,79,84,32,84,65,75,69,32,78,85,77,66,69,82,32,40,49,45,57,41,58,32,0
saving_msg: DB 13,83,65,86,73,78,71,32,68,73,82,69,67,84,76,89,32,84,79,32,70,82,69,72,68,32,83,68,46,46,46,13,0
verify_msg: DB 13,86,69,82,73,70,89,73,78,71,32,83,68,32,70,73,76,69,32,67,82,67,46,46,46,13,0
done_msg: DB 13,83,68,32,83,65,86,69,32,86,69,82,73,70,73,69,68,58,32,0
exists_msg: DB 13,70,73,76,69,32,69,88,73,83,84,83,32,45,32,78,79,84,32,79,86,69,82,87,82,73,84,84,69,78,46,32,83,32,84,79,32,82,69,84,82,89,46,13,0
no_msg: DB 13,78,79,32,67,79,77,80,76,69,84,69,32,84,65,75,69,32,73,78,32,80,73,67,79,32,82,65,77,13,0
crc_msg: DB 13,83,68,32,83,73,90,69,47,67,82,67,32,70,65,73,76,69,68,32,45,32,68,79,32,78,79,84,32,80,76,65,89,32,70,73,76,69,46,13,83,32,84,79,32,83,65,86,69,32,65,71,65,73,78,32,84,79,32,65,32,78,69,87,32,84,65,75,69,46,13,0
error_msg: DB 13,69,82,82,79,82,32,83,84,65,71,69,61,0
reason_msg: DB 32,82,69,65,83,79,78,61,0
detail_msg: DB 32,68,69,84,65,73,76,61,0
retry_msg: DB 13,73,70,32,83,65,86,69,32,70,65,73,76,69,68,44,32,83,32,84,79,32,82,69,84,82,89,32,87,73,84,72,32,78,69,87,32,84,65,75,69,32,78,85,77,66,69,82,46,13,0
block: DB 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
