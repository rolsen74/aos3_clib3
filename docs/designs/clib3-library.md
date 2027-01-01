# clib3.library for AmigaOS 3

Relinked applications should obtain the C runtime from a versioned Exec disk library. Keep code resident while applications are attached. Give each application an independent instance of the runtime's writable state, including stdio, errno, atexit handlers, locale, and allocator bookkeeping. Previously linked executables retain their embedded runtime. New builds use the shared runtime.

The client ABI uses the default 68k C calling convention and software floating-point ABI. The runtime preserves A4 as a normal callee-saved register. AmigaOS startup, Workbench messages, constructor and destructor ordering, and existing function and public-data semantics are part of the compatibility contract for supported relinked applications. The dynamic profile requires rebuilding against its headers and linking its startup and import archive.

## Runtime ownership and lifecycle

One resident library holds a read-only runtime image with absolute references. Each application receives a relocated copy of its code and data. Client imports call the library's Exec vectors. The runtime entries resolve the current task's copy and tail-call it with the original call frame. A native library gate provides version negotiation and application attachment. Link-time symbol inventory controls the import ABI. Public data lvalues are exposed through typed accessors in the dynamic headers. Private application code keeps ownership of its own constructors and global data.

The client opens and attaches before executing constructors or main. It runs C cleanup before detaching, then closes the Exec library. Attach failure releases partial state so a later attempt can succeed. Expunge waits for openers and attached contexts. Callback, signal, and interrupt paths must establish the data register for the context they actually use. Calls from a different task require an explicit attachment or context rule and must never fall back to another task's state.

## Detailed Implementation Plan

1. Build the resident image using the historical Classic skeleton lifecycle as a reference. Use the existing base-relative archive build to establish the data register model. Inspect Hunk code, initialized data, BSS and relocation records to determine exactly which addresses must be rebased per application. Verify that every supported runtime object can enter through the shared image and that callback entries recover the private data register.
2. Add versioned attach and detach vectors, template cloning, and cleanup. Create explicit assembly veneers for calls that must preserve return registers and stack layout. Audit variadics, structure returns, compiler helper interfaces, exception/unwind entry points, setjmp and longjmp, and calls that terminate the process before exporting them. Require an ABI manifest and reject mismatches at load time.
3. Integrate the application startup with the existing CLI and Workbench entry paths. Use runtime cleanup wrappers around main and preserve the application startup's exit status and Workbench message responsibilities. Implement public data accessors and conversion of all header macros that expose runtime objects. Resolve application-overridable hooks separately from library-owned globals.
4. Add build and install targets for the resident library, import archive, and dynamic headers. Test binary layout, library open/close/expunge, missing and incompatible library behavior, all enabled runtime APIs, independent overlapping processes, self-contained startup and cleanup, callback ABI, and unaffected static tests. Isolation assertions should verify that nested runs use independent allocations, errno, stdio and cleanup handlers. Mark end-to-end testing incomplete until these checks exercise applications linked to the resident library.

## Implementation evidence

- The default `make` target builds the resident from runtime objects with absolute data addressing. The resident image selects the floating-point-aware stdio implementation. `SHARED_UNIX=1` and `SHARED_NET=1` select companion object profiles and their corresponding vector entries. The resident, startup object, and import archive use the checked-in public headers.
- `shared/library.c` installs the standard Exec lifecycle vectors, the run gate, and the complete C runtime vector table. The LLVM Hunk linker emits the runtime executable. `shared/pack-runtime.py` locates its C entry table, combines its code, initialized data, and zero-fill storage, and records the absolute relocations. The resident copies and relocates that image for each run, flushes the instruction cache, and calls the new image's entry point.
- `shared/exports.def` lists the public runtime entries in ABI order. The C tables in `shared/library.c` and `shared/vectors.c` use that list. The checked-in import and dispatch stubs preserve the argument registers and caller's return address, including for setjmp. The run gate checks the library version, ABI revision, and profile bits before starting the application.
- `shared/client.c` opens before runtime startup. When attachment fails, it handles the Workbench startup message before returning an error. When attachment succeeds, the library delegates CLI and Workbench processing to the existing runtime and runs client constructors after private constructors, followed by client destructors before private cleanup. The client's library reference covers the synchronous call into main and is released on return. The shared build sets the existing resident flag, which prevents the automatic-detach path from letting a child outlive that reference and data.
- The build rejects mismatched archive/library pairs. Separately started Exec tasks, interrupt callbacks, hard-float clients, shell detachment, and application definitions that override runtime-owned writable globals require further ABI work. The native and Unix profiles have been exercised with multiple live contexts nested on one task. The network profiles link but need a real bsdsocket.library to test startup.
- `make shared-test CLANG=/path/to/clang VAMOS=/path/to/vamos` builds and runs a relinked smoke program in 68000 Vamos. It asserts malloc, errno and stdout isolation, stdio formatting, constructors, destructors, atexit and setjmp/longjmp, and return code 20 with an absent runtime. Existing printf, sscanf_64 and factorial programs have also been relinked and run.

## Delivered files and test status

The root makefile builds the shared runtime by default and provides a separate smoke-test target. The two existing startup sources under `src/` select the shared Workbench and application callback lists only when compiled for the shared target. `shared/library.c` owns opening, expunge, ABI checking, and loading the runtime image. `shared/runtime.c` initializes that image for the application's lifetime. `shared/client.c` and `shared/entry.S` own application entry, library acquisition, and the final reply to Workbench after closing the library. `shared/interface.h` defines the version 3 run gate contract. `shared/imports.S` enters the indexed Exec slots and `shared/dispatch.S` dispatches them through the current task's runtime. `shared/makefile`, `shared/smoke.c` and `shared/test.sh` build and exercise the resulting image.

The gate uses A6 for the library base, A0 for the application descriptor, D0 for the ABI identifier and A1 for the started result. A new incompatible gate requires an Exec library version bump before shipping. The resident registers the relocated image's vector table for the initiating task and removes it on return, restoring any enclosing run. Import veneers preserve the stack layout and all incoming registers. Each application's instance stays pinned by its Exec library reference and can be used from the initiating task. Different applications each attach their own context. Automatic shell detachment and interrupt entries still require a separately defined lifetime and register contract.

| Check | Result |
| --- | --- |
| Native shared build and executable linked with Clang/LLD | Passed in 68000 Vamos |
| Unix profile | Built and ran shared smoke |
| Network and Unix-network profiles | Linked; runtime startup requires bsdsocket.library V3 |
| Missing and mismatched library | Rejected with exit code 20 |
| Nested data instances, stdio and errno isolation, heap, qsort callback, application constructors/destructors, atexit and jump buffers | Passed in 68000 Vamos |
| Nonzero data-to-data relocation fixture | Passed with one linker-emitted relocation |
| Generated output deletion and rebuild | Passed for vector source and an installed header |
| Workbench and final expunge on native AmigaOS | Pending |
| Concurrent runs in independently scheduled AmigaOS processes | Pending |
