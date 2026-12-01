/* MPC port of kit src/fx/hs_env.c: the same key bus API and semantics (4 buses, last sender wins,
   a bus reads 0 once it has had no send for 100 ms), with only the storage changed.

   On the Sample every HS effect lives in one LADSPA library, so the kit keeps the bus in a static
   array. On the MPC each effect is its own .so, and a static array would be private to it, so the
   bus lives in a small shared-memory file instead: every HS plugin .so in the MPC process (and any
   other process, e.g. a test) maps the same /dev/shm file. Lock-free like the original: one 32-bit
   aligned store per field (atomic on armv7 and aarch64).

   Storage changes, nothing else:
   - shm via open("/dev/shm/...") + mmap, which is what glibc's shm_open does, so there is no librt
     dependency on the glibc 2.31 target and no new GLIBC symbol versions.
   - the timestamp is uint32 ms (a 64-bit store is not atomic on armv7); the age is the wrapping
     difference, so the 100 ms timeout is exact across the 49-day wrap.
   - if /dev/shm can't be mapped the bus falls back to a private static array (the kit's behaviour:
     instances inside one .so still share it). */
#include <fcntl.h>
#include <stdint.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include "hs_env.h"

#define HS_ENV_SHM_PATH "/dev/shm/hs_mpc_key_bus_v1"
#define HS_ENV_MAGIC 0x48534b42u   /* "HSKB" */

struct hs_env_bus {
    uint32_t magic;                     /* informational only; readers never wait on it */
    float peak[HS_ENV_BUSES];
    uint32_t ms[HS_ENV_BUSES];
};

static struct hs_env_bus private_bus;
static struct hs_env_bus *bus;          /* set once at load, read with an atomic load */

static struct hs_env_bus *map_bus(void)
{
    int fd = open(HS_ENV_SHM_PATH, O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0666);
    if (fd < 0) return 0;
    off_t size = lseek(fd, 0, SEEK_END);
    if (size < (off_t)sizeof(struct hs_env_bus) && ftruncate(fd, sizeof(struct hs_env_bus)) != 0) {
        close(fd);
        return 0;
    }
    void *p = mmap(0, sizeof(struct hs_env_bus), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (p == MAP_FAILED) return 0;
    struct hs_env_bus *b = p;
    __atomic_store_n(&b->magic, HS_ENV_MAGIC, __ATOMIC_RELAXED);
    return b;
}

static struct hs_env_bus *get_bus(void)
{
    struct hs_env_bus *b = __atomic_load_n(&bus, __ATOMIC_ACQUIRE);
    if (b) return b;
    /* only reached if the constructor didn't run: map once, the loser of a race unmaps its copy */
    struct hs_env_bus *mine = map_bus(), *expected = 0;
    if (!mine) mine = &private_bus;
    if (!__atomic_compare_exchange_n(&bus, &expected, mine, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
        if (mine != &private_bus) munmap(mine, sizeof *mine);
        return expected;
    }
    return mine;
}

/* map at dlopen so the audio thread never makes the syscalls; .init_array/.fini_array, no atexit */
__attribute__((constructor)) static void hs_env_load(void) { (void)get_bus(); }

__attribute__((destructor)) static void hs_env_unload(void)
{
    struct hs_env_bus *b = __atomic_exchange_n(&bus, (struct hs_env_bus *)0, __ATOMIC_ACQ_REL);
    if (b && b != &private_bus) munmap(b, sizeof *b);
}

static uint32_t now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint32_t)(t.tv_sec*1000LL + t.tv_nsec/1000000);
}

void hs_env_send(int bus_no, float peak)
{
    if (bus_no < 1 || bus_no > HS_ENV_BUSES) return;
    struct hs_env_bus *b = get_bus();
    __atomic_store(&b->peak[bus_no-1], &peak, __ATOMIC_RELAXED);
    __atomic_store_n(&b->ms[bus_no-1], now_ms(), __ATOMIC_RELEASE);
}

float hs_env_read(int bus_no)
{
    if (bus_no < 1 || bus_no > HS_ENV_BUSES) return 0;
    struct hs_env_bus *b = get_bus();
    uint32_t sent = __atomic_load_n(&b->ms[bus_no-1], __ATOMIC_ACQUIRE);
    if ((uint32_t)(now_ms() - sent) > 100) return 0;
    float peak;
    __atomic_load(&b->peak[bus_no-1], &peak, __ATOMIC_RELAXED);
    return peak;
}
