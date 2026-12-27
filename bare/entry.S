.section .multiboot,"a"
.align 4
.long 0x1BADB002, 0, -0x1BADB002
.section .text
.code32
.global _start
_start:
    cli
    cld
    mov $stack_top, %esp
    mov $pml4, %edi
    xor %eax,%eax
    mov $6144,%ecx
    rep stosl
    mov $pdpt+3,%eax
    mov %eax,pml4
    xor %ecx,%ecx
    mov $pds+3,%eax
1:  mov %eax,pdpt(,%ecx,8)
    add $4096,%eax
    inc %ecx
    cmp $4,%ecx
    jne 1b
    xor %ecx,%ecx
    mov $0x83,%eax
2:  mov %eax,pds(,%ecx,8)
    add $0x200000,%eax
    inc %ecx
    cmp $2048,%ecx
    jne 2b
    mov $pml4,%eax
    mov %eax,%cr3
    mov %cr4,%eax
    or $0x620,%eax
    mov %eax,%cr4
    mov $0xc0000080,%ecx
    rdmsr
    or $0x100,%eax
    wrmsr
    lgdt gdt_ptr
    mov %cr0,%eax
    and $0xfffffffb,%eax
    or $0x80000002,%eax
    mov %eax,%cr0
    ljmp $8,$long_start
.code64
long_start:
    mov $16,%ax
    mov %ax,%ds
    mov %ax,%es
    mov %ax,%ss
    mov $stack_top,%rsp
    call kora_boot
3:  hlt
    jmp 3b
.global port_write,port_read,barrier
port_write:
    mov %edi,%edx
    mov %esi,%eax
    cmp $0xe9,%edx
    jne 9f
    outb %al,%dx
    ret
9:
    outl %eax,%dx
    ret
port_read:
    mov %edi,%edx
    inl %dx,%eax
    ret
barrier:
    mfence
    ret
.align 8
gdt:
    .quad 0,0x00af9a000000ffff,0x00cf92000000ffff
gdt_ptr:
    .word 23
    .long gdt
.section .bss
.align 4096
pml4: .skip 4096
pdpt: .skip 4096
pds: .skip 16384
.skip 524288
stack_top:
.section .note.GNU-stack,"",@progbits
