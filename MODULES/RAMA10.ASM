; RAMA10.ASM -- RAM E195h-E23Eh: dial_entries (struct dial_entry[10], 170 B) as a label.
;   The modules index this cell with two element types of the same stride; either type at a C
;   definition changes the other group's indexing code, and two types at the linker is Warning 184, so the cell is laid
;   down here without a type; the modules keep their own typed declarations.  Generated from the RAM map table.
	.z180
	.bseg
	.public	_dial_entries
_dial_entries::			; E195  struct dial_entry[10], 170 B
	.ds	170
	.end
