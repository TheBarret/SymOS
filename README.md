# Symos 0.3.0 tiny

A tiny x86/64 bootable hobby kernel, custom low-memory, single-threaded, singleton for experimenting.  

<img width="1286" height="863" alt="bootlog" src="https://github.com/user-attachments/assets/1c52ea23-4598-48d5-9487-8a61f509aeff" />  


# File structure

```
 \symos\
        \README.MD
        \limine.conf
        \GNUmakefile
        \linkers-scripts\
        \kernel\GNUmakefile
        \kernel\src\main.c
        \kernel\src\core
        \kernel\src\core\arch
        \kernel\src\core\dev
        \kernel\src\core\services
        \kernel\src\ext\
        \kernel\src\lib\
```

# Architecture (x86-64) 
path: `\kernel\src\core\arch`

### boot.h
```c
    bool boot_protocol_ok(void);
    struct limine_framebuffer *boot_framebuffer(void);
    struct limine_memmap_response *boot_memmap(void);
    uint64_t boot_hhdm_offset(void);
    bool boot_memory_ok(void);
    struct limine_executable_address_response *boot_executable_address(void);
```

### cpu.h
```c
    static inline uint64_t rdtsc(void);
    static inline void outb(uint16_t port, uint8_t val);
    static inline uint8_t inb(uint16_t port);
    static inline void outw(uint16_t port, uint16_t val);
    static inline uint16_t inw(uint16_t port);
    static inline void outl(uint16_t port, uint32_t val);
    static inline uint32_t inl(uint16_t port);
    static inline void insw(uint16_t port, void *addr, uint64_t count);
    static inline void outsw(uint16_t port, const void *addr, uint64_t count);
    static inline void cpu_cli(void);
    static inline void cpu_sti(void);
    static inline void cpu_hlt(void);
    static inline void cpu_sti_hlt(void);
    static inline uint64_t cpu_irq_save(void);
    static inline void cpu_irq_restore(uint64_t flags);
    static inline uint64_t read_cr2(void);
    static inline uint64_t read_cr3(void);
    static inline void write_cr3(uint64_t v);
    static inline void invlpg(const void *addr);
    struct dt_ptr { uint16_t limit; uint64_t base; } __attribute__((packed));
    static inline void cpu_lgdt(const struct dt_ptr *p);
    static inline void cpu_lidt(const struct dt_ptr *p);
    static inline void cpu_ltr(uint16_t selector);
    __attribute__((noreturn)) static inline void cpu_halt_forever(void);
    static inline void cpuid(uint32_t leaf, uint32_t subleaf, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d);
    static inline void cpu_relax(void);
    static inline void cpu_lfence(void);
    static inline void cpu_sfence(void);
    static inline void cpu_mfence(void);
    static inline uint64_t rdtsc_ordered(void);
    static inline uint64_t rdmsr(uint32_t msr);
    static inline void wrmsr(uint32_t msr, uint64_t v);
    static inline uint64_t read_rflags(void);
    static inline uint64_t read_cr0(void);
    static inline uint64_t read_cr4(void);
    struct cpu_info {
        char     vendor[13];
        char     brand[49];
        char     hypervisor[13];
        uint32_t family, model, stepping;
        uint32_t max_leaf, max_ext_leaf;
        uint32_t logical_cpus;
        uint32_t threads_per_core;
        uint8_t  phys_bits, virt_bits;
    };
    const struct cpu_info *cpu_probe(void);
    bool cpu_has(enum cpu_feature f);
    const char *cpu_feature_name(enum cpu_feature f);
    bool cpu_is_virtualised(void);
    enum cpu_tsc_src cpu_tsc_source(void);
    const char *cpu_tsc_source_name(void);
    struct cpu_cache { uint8_t level; char type; uint32_t size; uint32_t line; uint16_t ways; };
    bool cpu_cache_get(uint32_t idx, struct cpu_cache *out);
    bool cpu_rdrand64(uint64_t *out);
    bool cpu_rdseed64(uint64_t *out);
    size_t cpu_backtrace(uint64_t *out, size_t max);
```

### gdt.h
```c
    void gdt_init(void);
```

### idt.h
```c
    void idt_init(void);
```

### isr.h
```c
    struct isr_frame {
        uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
        uint64_t rbp, rdi, rsi, rdx, rcx, rbx, rax;
        uint64_t vector
        uint64_t error;
        uint64_t rip, cs, rflags, rsp, ss;
    };
    void interrupt_dispatch(struct isr_frame *f);
    bool isr_has_error_code(int vector);
    const char *isr_exception_name(int vector);
    typedef void (*irq_handler_t)(void *ctx);
    int irq_register(int irq, irq_handler_t fn, void *ctx);
    void irq_unregister(int irq);
    struct irq_info {
        bool     registered;
        uint64_t count;
        uint64_t spurious;
        uint64_t unhandled;
    };
    struct irq_info irq_get_info(int irq);
```
### pmm.h
```c
    void pmm_init(void);
    uint64_t pmm_alloc(void);
    uint64_t pmm_alloc_contig(size_t count);
    void pmm_free(uint64_t phys, size_t count);
    void *pmm_phys_to_virt(uint64_t phys);
    uint64_t pmm_virt_to_phys(const void *virt);
    struct pmm_stats {
        size_t total_frames;
        size_t free_frames;
    };
    struct pmm_stats pmm_get_stats(void);
```

### vmm.h
```c
    void vmm_init(void);
    bool vmm_map(uint64_t virt, uint64_t phys, uint64_t flags);
    bool vmm_unmap(uint64_t virt);
    bool vmm_protect(uint64_t virt, uint64_t flags);
    uint64_t vmm_translate(uint64_t virt);
    uint64_t vmm_root_phys(void);
    bool vmm_ready(void);
```

### heap.h
```c
    void heap_init(void);
    void *kmalloc(size_t size);
    void *kzalloc(size_t size);
    void kfree(void *ptr);
    void *krealloc(void *ptr, size_t new_size);
    struct heap_stats {
        size_t chunks;
        size_t blocks;
        size_t blocks_free;
        size_t bytes_used;
        size_t bytes_free;
        size_t largest_free;
    };
    struct heap_stats heap_get_stats(void);
    void heapcheck(void);
```

### pic.h
```c
    void pic_init(void);
    void pic_mask(int irq);
    void pic_unmask(int irq);
    void pic_eoi(int irq);
    bool pic_irq_is_spurious(int irq);
```

### serial.h
```c
    bool serial_init(void);
```
# Devices
path: `\kernel\src\core\dev`

### console.h
```c
    struct console_sink {
        const char *name;
        void (*write)(const char *buf, size_t len);
    };
    int console_register(const struct console_sink *sink);
    void console_write(const char *buf, size_t len);
    void console_putc(char c);
    const struct isa_periph *get_console(void);
```

### keyboard.h
```c
    bool kbd_init(void);
    enum kbd_event kbd_poll(char *out);
    char kbd_getchar(void);
    enum kbd_event kbd_wait(char *out);
```

### timer.h
```c
    void timer_init(uint32_t hz);
    uint32_t timer_hz(void);
    uint64_t timer_ticks(void);
    uint64_t uptime_ms(void);
    void timer_sleep_ms(uint64_t ms);
    int  timer_after(uint64_t ms, void (*cb)(void *), void *arg);
    int  timer_cancel(int id);
    void timer_drain(void);
    uint64_t ms_to_ticks_floor(uint64_t ms);
    uint64_t ms_to_ticks_ceil (uint64_t ms);
    uint64_t ms_to_ticks_round(uint64_t ms);
    uint64_t timer_divisor(void);
    size_t   timer_tasks_active(void);
    size_t   timer_tasks_pending(void);
```

### vfs.h
```c
    struct vfs_file;
    struct vfs_stat {
        enum vfs_type type;
        uint64_t size;
    };
    void vfs_init(void);
    struct vfs_file *vfs_open(const char *path, int flags);
    void vfs_close(struct vfs_file *f);
    long vfs_read(struct vfs_file *f, void *buf, size_t n);
    long vfs_write(struct vfs_file *f, const void *buf, size_t n);
    long vfs_lseek(struct vfs_file *f, long off, int whence);
    int vfs_mkdir(const char *path);
    int vfs_unlink(const char *path);
    int vfs_stat(const char *path, struct vfs_stat *out);
    bool vfs_readdir(const char *path, size_t *iter, char *name);
```

# Devices
path: `\kernel\src\core\services`

### logger.h
```c
    bool log_open(const char *path);
    bool log_close(void);
    int log_write(const char *fmt, ...);
```

### loop.h
```c
    typedef uint32_t (*task_run_fn)(void *ctx, uint32_t budget);
    struct task {
        const char  *name;
        task_run_fn  run;
        void        *ctx;
        uint32_t     budget;
        uint32_t     period;
        uint32_t     limit_ticks;
        uint32_t     bit;
        uint64_t     next_due;
        uint64_t     runs;
        uint64_t     units;
        uint32_t     max_units;
        uint64_t     max_ticks;
        uint64_t     slow;
    };
    bool loop_add(struct task *t);
    void loop_wake(struct task *t);
    __attribute__((noreturn)) void loop_run(void (*idle_fn)(void));
    struct loop_stats {
        uint64_t passes;
        uint64_t halts;
        uint32_t tasks;
    };
    struct loop_stats loop_get_stats(void);
    const struct task *loop_get_task(uint32_t index);
```

# Core
path: `\kernel\src\core\`

### cmd.h
```c
    struct cmd_args {
        int argc;
        const char *const *argv;
        uint64_t num[CMD_MAX_ARGS];
    };
    struct sym_cmd {
        const char *name;
        const char *params;
        const char *help;
        int (*fn)(const struct cmd_args *a);
    };
    #define SYM_COMMAND(id, params_, help_, fn_);
    int cmd_dispatch(int argc, char **argv);
    const struct sym_cmd *cmd_find(const char *name);
    size_t cmd_count(void);
    const struct sym_cmd *cmd_at(size_t i);
    void cmd_print_usage(const struct sym_cmd *c);
    const char *cmd_current(void);
    int cmd_selfcheck(void);
```

### ext.h
```c
    struct sym_ext {
        const char *name;
        int (*init)(void);
        int prio;
    };
    #define SYM_EXTENSION(id, init_fn, prio_)
    void ext_init_all(void);
    const char *ext_current(void);
    size_t ext_count(void);
```

### klog.h
```c
    void klog_init(bool state);
    void klog(const char *fmt, ...);
    void klog_ext(const char *fmt, ...);
    void klog_info(const char *fmt, ...);
    void klog_warning(const char *fmt, ...);
    void klog_error(const char *fmt, ...);
```

### kprintf.h
```c
    void kprintf(const char *fmt, ...);
    void kvprintf(const char *fmt, va_list ap);
    int ksnprintf(char *buf, size_t cap, const char *fmt, ...);
    int kvsnprintf(char *buf, size_t cap, const char *fmt, va_list ap);
    typedef void (*kemit_fn)(void *ctx, char c);
    void kvformat(kemit_fn emit, void *ctx, const char *fmt, va_list ap);
```

### panic.h
```c
    __attribute__((noreturn, format(printf, 3, 4))) void panic_at(const char *file, int line, const char *fmt, ...);
    struct isr_frame;
    __attribute__((noreturn)) void panic_exception(const struct isr_frame *f);
    #define PANIC(...)  panic_at(__FILE__, __LINE__, __VA_ARGS__);
```

### shell.h
```c
    void shell_init(void);
    void shell_tick(char c);
    __attribute__((noreturn)) void shell_run(void);
```

# Library
path: `\kernel\src\lib\`

### Mem.h (memory operations)
```c
  void *memcpy(void *restrict dest, const void *restrict src, size_t n);
  void *memset(void *s, int c, size_t n);
  void *memmove(void *dest, const void *src, size_t n);
  int memcmp(const void *a, const void *b, size_t n);
  void *memchr(const void *s, int c, size_t n);
  void explicit_bzero(void *p, size_t n);
  static inline bool is_power_of_two(size_t x);
  static inline size_t align_up(size_t x, size_t align);
  static inline size_t align_down(size_t x, size_t align);
  static inline uintptr_t ptr_align_up(uintptr_t x, size_t align);
  static inline uintptr_t ptr_align_down(uintptr_t x, size_t align);
  static inline bool bit_test(uint64_t word, unsigned bit);
  static inline uint64_t bit_set(uint64_t word, unsigned bit);
  static inline uint64_t bit_clear(uint64_t word, unsigned bit);
```
### string.h (string helpers)
```c
  size_t strlen(const char *s);
  int strcmp(const char *a, const char *b);
  int strncmp(const char *a, const char *b, size_t n);
  char *strcpy(char *dest, const char *src);
  char *strncpy(char *dest, const char *src, size_t n);
  char *strchr(const char *s, int c);
  char *strrchr(const char *s, int c);
  char *strcat(char *dest, const char *src);
  char *strncat(char *dest, const char *src, size_t n);
  size_t strspn(const char *s, const char *accept);
  size_t strcspn(const char *s, const char *reject);
  char *strpbrk(const char *s, const char *accept);
  char *strstr(const char *haystack, const char *needle);
  uint64_t strtoull(const char *s, char **endp, int base);
  int64_t strtoll(const char *s, char **endp, int base);
  bool kstrtoull(const char *s, uint64_t *out);
```

### random.h (Deterministic, non-cryptographic pseudo-random source)
```c
    void rnd_init(uint16_t seed);
    uint16_t rnd_next(void);
    uint8_t rnd_ring_byte(uint32_t off);
```

### color.h (VGA-friendly color helpers)
```c
    typedef struct { uint8_t r, g, b; } color_rgb_t;
    color_rgb_t color_to_rgb(color_t c);
    color_t color_from_rgb(uint8_t r, uint8_t g, uint8_t b);
    color_t color_blend(color_t a, color_t b, uint8_t alpha);
    uint8_t color_luma(color_t c);
    bool color_is_bright(color_t c);
    color_t color_lighten(color_t c);
    color_t color_darken(color_t c);
    color_t color_invert(color_t c);
    color_t color_contrast_fg(color_t bg);
    /* Flanterm (fbcon) interface conversion */
    static inline void color_to_fbcon(color_t c, uint8_t *colour, bool *bright)
    static inline color_t color_from_fbcon(uint8_t colour, bool bright)
    static inline uint32_t color_rgb_pack(uint8_t r, uint8_t g, uint8_t b)
    static inline color_rgb_t color_rgb_unpack(uint32_t packed)
    static inline uint32_t color_to_rgb_packed(color_t c)
    static inline color_t color_from_rgb_packed(uint32_t packed)
```

# Extensions

path: `\kernel\src\ext\<name>\<name>.c` (ideal format)

- assets   : static font data
- fbcon    : c99 Flanterm (mitsuki terminal)
- lz4      : LZ4 compressor/decompressor
- memory   : memory inspect/testers
- system   : system built-in commands
- tools    : tools module (accumulative)
