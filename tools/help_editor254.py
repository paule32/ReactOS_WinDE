"""Compatibility entry point for scripts using the original Stage 254 filename."""
if __package__:
    from .help_editor import *
else:
    from help_editor import *

if __name__ == "__main__":
    main()
