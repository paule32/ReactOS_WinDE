"""Stage 214 rich printing command-line entry point; original printserver202.py remains compatible."""
if __package__ in (None, ''):
    from printserver202 import main
else:
    from .printserver202 import main
if __name__ == '__main__':
    main()
