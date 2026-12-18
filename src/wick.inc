static void wick_init(void) {  }
static void wick_tick(void) {  }
static void wick_leave(int c) {  }
static bool wick_active(int c) { return false; }
static bool wick_hit(int c, int damage) { return false; }
static bool wick_use(int c, int item, int x, int y, int z) { return false; }
static bool wick_protected(int x, int y, int z) { return false; }
static bool wick_void(int c) { return false; }
static bool wick_consume_soup(int c) { return true; }
static bool wick_hook(int c, int x, int y, int z) { return false; }
