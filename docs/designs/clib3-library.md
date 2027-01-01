# clib3.library for AmigaOS 3

Relinked applications should obtain the C runtime from a versioned Exec disk library. Keep code resident while applications are attached. Give each application an independent instance of the runtime's writable state, including stdio, errno, atexit handlers, locale, and allocator bookkeeping. Previously linked executables retain their embedded runtime. New builds use the shared runtime.

The initial client ABI uses the current default 68k C calling convention and software floating-point ABI. Client objects that use A4 for their own small data need thunk and callback support before that client mode can be enabled. AmigaOS startup, Workbench messages, constructor and destructor ordering, and existing function and public-data semantics are part of the compatibility contract for supported relinked applications. The dynamic profile requires rebuilding against its headers and linking its startup and import archive.

## Runtime ownership and lifecycle

One resident library manages the immutable runtime code and a read-only template of initial data. The template is linked with base-relative references, so each application can run the same code against its private initialized data. Client imports enter through generated assembly veneers and establish the runtime data register for the call. A native library gate provides version negotiation and application attachment. Link-time symbol inventory controls the import ABI. Public data lvalues are exposed through typed accessors in the dynamic headers. Private application code keeps ownership of its own constructors and global data.

The client opens and attaches before executing constructors or main. It runs C cleanup before detaching, then closes the Exec library. Attach failure releases partial state so a later attempt can succeed. Expunge waits for openers and attached contexts. Callback, signal, and interrupt paths must establish the data register for the context they actually use. Calls from a different task require an explicit attachment or context rule and must never fall back to another task's state.

## Detailed Implementation Plan

1. Build the resident image using the historical Classic skeleton lifecycle as a reference. Use the existing base-relative archive build to establish the data register model. Inspect Hunk code, initialized data, BSS and relocation records to determine exactly which addresses must be rebased per application. Verify that every supported runtime object can enter through the shared image and that callback entries recover the private data register.
2. Add versioned attach and detach vectors, template cloning, and cleanup. Create explicit assembly veneers for calls that must preserve return registers and stack layout. Audit variadics, structure returns, compiler helper interfaces, exception/unwind entry points, setjmp and longjmp, and calls that terminate the process before exporting them. Require an ABI manifest and reject mismatches at load time.
3. Integrate the application startup with the existing CLI and Workbench entry paths. Use runtime cleanup wrappers around main and preserve the application startup's exit status and Workbench message responsibilities. Implement public data accessors and conversion of all header macros that expose runtime objects. Resolve application-overridable hooks separately from library-owned globals.
4. Add build and install targets for the resident library, import archive, and dynamic headers. Test binary layout, library open/close/expunge, missing and incompatible library behavior, all enabled runtime APIs, independent overlapping processes, self-contained startup and cleanup, callback ABI, and unaffected static tests. Share-execution assertions should verify the two process contexts address the same code and different data. Mark end-to-end testing incomplete until these checks exercise applications linked to the resident library.

## Implementation evidence

- The default `make` target builds the resident directly from small-data runtime objects. The resident image selects the floating-point-aware stdio implementation. `SHARED_UNIX=1` and `SHARED_NET=1` select companion object profiles before code generation. Each output ships a mutually compatible resident image, startup object, import archive, and public headers.
- `shared/resident.c` installs the standard Exec lifecycle vectors and an immutable layout vector. With GNU ld's `amiga_bss` emulation, the emitted data Hunk contains initialized bytes and zero-fill storage together. It is cloned per call and pointers in the linker-generated data-to-data relocation table are rebased. `shared/run.S` enters that copied data image using the same A4 bias as `src/nrcrt0.S`.
- `shared/generate.py` builds an ordered symbol table and tail imports that preserve the stack and all registers, including the caller's return address for setjmp. It generates typed data accessors and rejects a different installed ABI at entry before the client can use runtime imports. The fingerprint includes the generated symbol order, selected profile, public headers and shared interface definitions.
- `shared/client.c` opens before runtime startup. When attachment fails, it handles the Workbench startup message before returning an error. When attachment succeeds, the library delegates CLI and Workbench processing to the existing runtime and runs client constructors after private constructors, followed by client destructors before private cleanup. The client's library reference covers the synchronous call into main and is released on return. The shared build sets the existing resident flag, which prevents the automatic-detach path from letting a child outlive that reference and data.
- The initial supported client ABI reserves A4 throughout application code and callbacks. The build intentionally rejects mismatched archive/library pairs. Separately started Exec tasks, interrupt callbacks, hard-float and small-data clients, shell detachment, and application definitions that override runtime-owned writable globals require further ABI work. The native and Unix profiles have been exercised with multiple live contexts nested on one task. The network profiles link but need a real bsdsocket.library to test startup.
- `make shared-test CLANG=/path/to/clang VAMOS=/path/to/vamos` builds and runs a relinked smoke program in 68000 Vamos. It asserts malloc, errno and stdout isolation, stdio formatting, constructors, destructors, atexit and setjmp/longjmp, and return code 20 with an absent runtime. Existing printf, sscanf_64 and factorial programs have also been relinked and run.

## Delivered files and test status

The root makefile builds the shared runtime by default and provides a separate smoke-test target. The two existing startup sources under `src/` select the shared Workbench and application callback lists only when compiled for the shared target. `shared/resident.c` owns opening, expunge, ABI checking and data cloning. `shared/run.S` and `shared/runtime.c` activate the context for the application's lifetime. `shared/client.c` and `shared/entry.S` own application entry, library acquisition, and the final reply to Workbench after closing the library. `shared/interface.h` defines the v1 run gate contract. `shared/generate.py` generates import veneers and runtime data accessors. `shared/makefile`, `shared/smoke.c` and `shared/test.sh` build and exercise the resulting image.

The gate uses A6 for the library base, A0 for the application descriptor, D0 for the compatibility fingerprint and A1 for the started result. A new incompatible gate requires an Exec library version bump before shipping. The A4 value is installed at application entry and preserved until return, with client objects reserving it. Import veneers preserve the stack layout and all incoming registers. Each application's instance stays pinned by its Exec library reference. Only code in the initiating task with the live A4 context can use that instance. Different applications each attach their own context. Automatic shell detachment and interrupt entries still require a separately defined lifetime and register contract.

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
