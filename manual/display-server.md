# Building a local display server

Run the headless [client and server](../examples/display-server.c) on Linux from the repository root.

```sh
cc -std=c11 -O2 -Ikernels examples/display-server.c -lm -o display-server
./display-server
```

The example keeps both endpoints in one process. It passes a temporary file with a 2 by 2 native ARGB image over a Unix sequenced-packet socket, reads a bounded snapshot, composites it at (1, 1) and routes an output-space pointer at (2, 1) back to the client at (1, 0). The transparent pixel shows the background. The sample protocol is deliberately local and independent of X11 and Wayland.

## From headless to scanout

1. Use [display-channel](mulib-display-channel.md) for framed requests. Keep IDs scoped to each authenticated client. Check ownership and quotas before importing any buffer. The example uses a trusted socket pair. For external clients validate descriptor types and sizes, avoid blocking reads on the event loop, and agree on how to keep buffers immutable until release.
2. Maintain a bottom-to-top [layer array](mulib-display-layers.md). Assign server-wide layer IDs and keep a mapping back to the owning client and its local ID. Repaint old and new window bounds and use the same array for input picking.
3. Acquire an authorized DRM session, enable atomic capability and enumerate compatible outputs using the existing drm-kms and drm-output kernels. Save prior configuration. For explicit GPU layouts use [kms-formats](mulib-kms-formats.md) and [kms-pipeline](mulib-kms-pipeline.md) to check a format and register matching GEM components. Handle synchronization and buffer lifetime separately.
4. For CPU drawing create two [kms-present](mulib-kms-present.md) buffers instead. Replace the example's destination with a borrowed view of the back buffer. Start with a full repaint to initialize each buffer. Create the mode blob and use mulib_kms_configure on the chosen route. Pass false for test only, then true to test and activate the front buffer.
5. Poll client sockets, input and the DRM fd. Submit the finished back buffer with a unique cookie. Feed completion cookies from mulib_drm_pageflip_read to mulib_kms_complete. Keep both buffers immutable while a flip is pending. Repaint the recycled buffer only after completion.
6. On shutdown drain outstanding work and restore the saved output state before removing framebuffers and releasing the session. Re-enumerate on hotplug. Session management, hotplug policy, client authorization and scheduling are host responsibilities.

The [focused tests](../tests/test_display_server.c) inject ioctl responses and use real file mapping and descriptor passing. They do not require a physical display.
