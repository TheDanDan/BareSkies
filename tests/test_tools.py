"""No USB hardware, pyserial installation or network listener required."""
import sys
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import Mock, MagicMock, patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
serial = MagicMock()
with patch.dict(sys.modules, {"serial": serial, "serial.tools": serial.tools,
                              "serial.tools.list_ports": serial.tools.list_ports}):
    import bridge
    import flash


class ToolsTest(unittest.TestCase):
    def setUp(self):
        serial.reset_mock()
        self.b = bridge.Bridge("fake")

    def test_slow_client_and_reuse(self):
        slow, fast = bridge.Client(Mock()), bridge.Client(Mock())
        self.b.clients[:2] = slow, fast
        for _ in range(slow.out.maxsize + 1):
            self.b.receive(bridge.F_DATA, 0, b"blocked")
        slow.sock.close.assert_called_once()
        slow.sock.sendall.assert_not_called()
        self.assertIsNone(self.b.clients[0])
        self.assertIs(self.b.clients[1], fast)
        self.b.clients[0] = bridge.Client(Mock())
        self.b.drop(0, slow, True)
        self.assertIsNotNone(self.b.clients[0])
        self.b.receive(bridge.F_DATA, 1, b"pong")
        self.b.receive(bridge.F_CLOSE, 1, b"")
        self.b.writer_loop(1, fast)
        fast.sock.sendall.assert_called_once_with(b"pong")
        fast.sock.close.assert_called_once()

    def test_resync(self):
        for action in (lambda: self.b.receive(bridge.F_HELLO, 0, b""), self.b.reconnect):
            self.b.clients[1] = bridge.Client(Mock())
            action()
            self.assertFalse(any(self.b.clients))
            self.b.ser.write.assert_called_with(bytes([bridge.MAGIC, bridge.F_HELLO, 0, 0, 0]))

    def test_log(self):
        line = bridge.clean_log(b"hi\x1b[2J\x00\r\n\x08\xc2\x9b!")
        self.assertEqual(line, "hi[2J!")

    @patch.object(bridge.threading, "Thread")
    @patch.object(bridge.socket, "socket")
    def test_bind(self, socket, thread):
        socket.return_value.accept.side_effect = StopIteration
        with self.assertRaises(StopIteration):
            self.b.serve(1234)
        socket.return_value.bind.assert_called_with(("127.0.0.1", 1234))
        with self.assertRaises(StopIteration):
            self.b.serve(1234, lan=True)
        socket.return_value.bind.assert_called_with(("0.0.0.0", 1234))

    @patch.object(flash.time, "sleep")
    def test_touch(self, sleep):
        serial.Serial.reset_mock()
        serial.tools.list_ports.comports.return_value = [
            SimpleNamespace(vid=vid, pid=pid, device=name)
            for vid, pid, name in [(0x2e8a, 10, "server"), (0x2e8a, 9, "other"), (123, 10, "unrelated")]
        ]
        flash.touch_ports()
        serial.Serial.assert_called_once_with("server", 1200)
        serial.Serial.reset_mock()
        flash.touch_ports(True)
        self.assertEqual([call.args[0] for call in serial.Serial.call_args_list], ["server", "other"])


if __name__ == "__main__":
    unittest.main()
