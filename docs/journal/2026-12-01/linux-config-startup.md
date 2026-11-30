# Linux startup crash when reading configuration

The dragon-lock trace initializer in `drakan_input_glue.cpp` checks `deep_logging` before `main()` when
`DRAKAN_DRAGON_LOCK_TRACE` is unset. In the reported Linux build, the initializer ran before the configuration
map was constructed. The first insertion into that map crashed. [Issue #29](https://github.com/ChristopherVR/Drakan2PC/issues/29)

The parsed configuration now lives in a function-local static. The first call loads `drakan.ini` and publishes
the complete map for later reads. The `config_startup` CTest case reads a fixture's `deep_logging` value before
`main()`. It reproduced SIGSEGV with GCC 11 on Ubuntu before the fix and passed afterward on Ubuntu and Windows.

The native Ubuntu build also exposed a GCC 11 error in the VU1 block compiler. GCC rejected `bi.count` as a
template argument when `bi` was a local `constexpr` reference. Passing the block count directly from the
same compile-time table let all four VU1 slices compile and the game link.
