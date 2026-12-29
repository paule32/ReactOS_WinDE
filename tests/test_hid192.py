"""Check shared boot/idle event routing, and the real driver against the DMA model."""
import _repo  # Set up project imports for direct test execution.
import pathlib, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]

class SharedHID192(unittest.TestCase):
    def test_shared_boot_and_idle(self):
        kernel = (ROOT / 'src/kernel/kernel.asm').read_text()
        boot = kernel.split('call usb30_boot', 1)
        self.assertEqual(len(boot), 2)
        self.assertIn('cmp eax,BOOT_TARGET_C64', boot[1])
        self.assertIn('cmp eax,BOOT_TARGET_AMIGA', boot[1])
        self.assertIn('call usb30_idle\n%endif\n call input_idle', kernel)
        bridge = (ROOT / 'src/kernel/wm/usb30.asm').read_text()
        self.assertIn('call input_push', bridge)
        self.assertNotIn('BOOT_TARGET_', bridge)

    def test_shared_mouse_and_keyboard_dispatch(self):
        source = (ROOT / 'src/drivers/input/inputtest.asm').read_text()
        mouse = source.split('.mouse:', 1)[1].split('.done:', 1)[0]
        self.assertIn('cmp dword [BI+BI_TARGET],BOOT_TARGET_AMIGA\n je .amiga_mouse', mouse)
        self.assertIn('cmp dword [BI+BI_TARGET],BOOT_TARGET_C64\n je .amiga_mouse', mouse)
        self.assertIn('call gfx_mouse_event', mouse)
        self.assertIn('call wm_input', mouse)
        self.assertIn('call retro_wb_event', mouse)
        self.assertIn('call retro_wb_key173', source)
        self.assertIn('call console_key', source)
        self.assertIn('call textui30_event', source)

if __name__ == '__main__':
    unittest.main()
