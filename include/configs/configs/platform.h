#ifndef FE6_CONFIG_PLATFORM_H
#define FE6_CONFIG_PLATFORM_H

/* The build target selects the platform. Shared code uses #if, not #ifdef. */
#ifndef CONFIG_PLATFORM_GBA
#define CONFIG_PLATFORM_GBA 0
#endif

#ifndef CONFIG_PLATFORM_NATIVE
#define CONFIG_PLATFORM_NATIVE 0
#endif

#if (CONFIG_PLATFORM_GBA != 0 && CONFIG_PLATFORM_GBA != 1) || \
	(CONFIG_PLATFORM_NATIVE != 0 && CONFIG_PLATFORM_NATIVE != 1)
#error "Platform flags must be 0 or 1"
#elif CONFIG_PLATFORM_GBA == CONFIG_PLATFORM_NATIVE
#error "Select exactly one of CONFIG_PLATFORM_GBA and CONFIG_PLATFORM_NATIVE"
#endif

#endif
