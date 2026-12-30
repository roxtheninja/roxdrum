# Roxdrum 1.9.3

- The breaks no longer jump between slices or drift from the bass. A break loaded while stopped (at power-on, with a song or a project) was being unpacked twice at once on the FM-1, and pieces of it ended up out of place. Changing the break while playing loaded it well, which is why that seemed to cure it.
- A test that pretends the FM-1's interrupts now checks every way of loading a break.

It includes what 1.9.2 brought: whole pads and less work for the processor.
