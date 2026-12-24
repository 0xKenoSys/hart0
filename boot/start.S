.option norelax
.section .text.start, "ax"      # "ax"比image_def多个x，代表可执行代码
.global _start

_start:

    la   sp, __stack_top        # sp = __stack_top; （设好栈顶）

    // 1.把 .data初值从Flash抄到RAM
    la   t0, __data_start       # t0 = RAM 起点
    la   t1, __data_end         # t1 = RAM 终点
    la   t2, __data_lma         # t2 = Flash 存档起点
.Ldata_loop:
    bgeu t0, t1, .Ldata_done    # if (t0 > t1) goto .Ldata_done;
    lw   t3, 0(t2)              # t3 = *(int *)t2; （从Flash读4字节）
    sw   t3, 0(t0)              # *(int *)t0 = t3; （写进RAM）
    addi t0, t0, 4              # t0 = t0 + 4;
    addi t2, t2, 4              # t2 = t2 + 4;
    j    .Ldata_loop            # goto .Ldata_loop; （跳回上面继续）
    .Ldata_done:

    la   t0, __bss_start        # t0 = bss 起点
    la   t1, __bss_end          # t1 = bss 终点
.Lbss_loop:
    bgeu t0, t1, .Lbss_done     # if (t0 > t1) goto .Lbss_done;
    sw   zero, 0(t0)            # *(int *)t0 = 0; （zero寄存器永远是0）
    addi t0, t0, 4              # t0 = t0 + 4;
    j    .Lbss_loop             # goto .Lbss_loop;
.Lbss_done:

    // 3. 进C语言函数；万一返回就在原地休眠兜底
    call kmain                  # kmain();
.Lhang:
    wfi                         #让CPU休眠省电
    j    .Lhang                 #goto .Lhang;
