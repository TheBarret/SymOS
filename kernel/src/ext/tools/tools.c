#include <stdbool.h>
#include <stdint.h>
#include <lib/mem.h>
#include <lib/string.h>
#include <core/version.h>
#include <core/dev/console.h>
#include <core/kprintf.h>
#include <core/klog.h>
#include <core/cmd.h>
#include <core/ext.h>

// codebase: 0.3.0

/* Memory test */
#include <ext/tools/memtest.h>
SYM_COMMAND(memtest, "", "Perform Memory test", cmd_memtest_fn);

/* extension greeter */
static int tools_ext_init(void) { return 0; }
SYM_EXTENSION(extra, tools_ext_init, EXT_PRIO_APPLET);
