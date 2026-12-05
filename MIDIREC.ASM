; MIDIREC v0.1 - record GM1 Soft Thru, save SMF0 to LDOS
        ORG 6000h
start:
        LD (savedsp),SP
        XOR A
        LD (fileopen),A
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
        LD HL,drive_msg
        CALL print
drive_key:
        CALL 002Bh
        CP 1
        JP Z,exit
        CP 48
        JP C,drive_key
        CP 56
        JP NC,drive_key
        LD (filename+11),A
        CALL put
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
        LD (filename+5),A
        CALL put
        LD HL,filename
        LD DE,fcb
        CALL 441Ch
        LD DE,fcb
        LD HL,sector
        LD B,1
        CALL 4420h
        JP NZ,dos_error
        JP NC,exists
        LD A,1
        LD (fileopen),A
        LD HL,0FFFFh
        LD (crc),HL
        LD HL,saving_msg
        CALL print
        LD A,5
        LD (stage),A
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
        LD HL,block
        LD (cursor),HL
        LD A,16
        LD (count),A
write_byte:
        LD HL,(cursor)
        LD A,(HL)
        INC HL
        LD (cursor),HL
        PUSH AF
        CALL crc_byte
        POP AF
        LD DE,fcb
        CALL 001Bh
        JP NZ,dos_error
        LD HL,(remain)
        DEC HL
        LD (remain),HL
        LD A,H
        OR L
        JP Z,finish
        LD A,(count)
        DEC A
        LD (count),A
        JP NZ,write_byte
        JP next_block
finish:
        LD DE,fcb
        CALL 4428h
        JP NZ,dos_error
        XOR A
        LD (fileopen),A
        LD HL,(crc)
        LD DE,(expected)
        LD A,H
        CP D
        JP NZ,crc_error
        LD A,L
        CP E
        JP NZ,crc_error
        LD HL,done_msg
        CALL print
        JP exit
exists:
        LD DE,fcb
        CALL 4428h
        LD HL,exists_msg
        CALL print
        JP exit
no_take:
        LD HL,no_msg
        CALL print
        JP exit
crc_error:
        LD HL,crc_msg
        CALL print
        JP exit
dos_error:
        LD (detail),A
        LD A,5
        JP reason_error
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
        LD A,(fileopen)
        OR A
        JP Z,error_print
        LD DE,fcb
        CALL 4428h
        XOR A
        LD (fileopen),A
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
stage: DB 0
reason: DB 0
detail: DB 0
remain: DW 0
expected: DW 0
crc: DW 0
cursor: DW 0
count: DB 0
filename: DB 84,65,75,69,48,49,47,77,73,68,58,48,13
banner: DB 13,77,73,68,73,82,69,67,32,86,48,46,49,32,45,32,71,77,49,32,82,69,67,79,82,68,69,82,13,82,61,82,69,67,79,82,68,32,40,82,69,80,76,65,67,69,83,32,82,65,77,32,84,65,75,69,41,32,83,61,83,65,86,69,32,76,65,83,84,32,81,61,81,85,73,84,13,0
record_msg: DB 13,82,69,67,79,82,68,73,78,71,32,45,32,83,69,76,69,67,84,32,80,65,84,67,72,32,84,72,69,78,32,80,76,65,89,13,66,82,69,65,75,32,84,79,32,83,84,79,80,32,65,78,68,32,83,65,86,69,13,0
drive_msg: DB 13,68,69,83,84,73,78,65,84,73,79,78,32,76,68,79,83,32,68,82,73,86,69,32,40,48,45,55,41,58,32,0
take_msg: DB 13,84,65,75,69,32,78,85,77,66,69,82,32,40,49,45,57,41,58,32,0
saving_msg: DB 13,83,65,86,73,78,71,32,77,73,68,73,32,70,73,76,69,46,46,46,13,0
done_msg: DB 13,83,65,86,69,68,32,84,65,75,69,48,120,47,77,73,68,32,45,32,67,82,67,32,79,75,13,0
exists_msg: DB 13,70,73,76,69,32,69,88,73,83,84,83,32,45,32,78,79,84,32,79,86,69,82,87,82,73,84,84,69,78,46,32,83,32,84,79,32,82,69,84,82,89,46,13,0
no_msg: DB 13,78,79,32,67,79,77,80,76,69,84,69,32,84,65,75,69,32,73,78,32,80,73,67,79,32,82,65,77,13,0
crc_msg: DB 13,67,82,67,32,70,65,73,76,69,68,32,45,32,68,79,32,78,79,84,32,85,83,69,32,70,73,76,69,46,32,83,65,86,69,32,84,79,32,78,69,87,32,84,65,75,69,46,13,0
error_msg: DB 13,69,82,82,79,82,32,83,84,65,71,69,61,0
reason_msg: DB 32,82,69,65,83,79,78,61,0
detail_msg: DB 32,68,69,84,65,73,76,61,0
retry_msg: DB 13,73,70,32,83,65,86,69,32,70,65,73,76,69,68,44,32,83,32,84,79,32,82,69,84,82,89,32,87,73,84,72,32,78,69,87,32,84,65,75,69,32,78,85,77,66,69,82,46,13,0
fcb: DB 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
block: DB 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
sector: DB 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
