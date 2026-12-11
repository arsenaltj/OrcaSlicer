"""No real process/Job: injected persistence errors and bounded hold AST."""
import ast
import inspect
from types import SimpleNamespace
from unittest.mock import patch
import unittest
import retention


class Held(BaseException):pass


class RetentionTests(unittest.TestCase):
    def test_outer_finally_holds_even_if_failure_reporting_or_interrupt_raises(self):
        owner=SimpleNamespace(RETAINED_RECOVERY=[object()])
        for error in (OSError('terminal write failed'),KeyboardInterrupt(),SystemExit(2)):
            with self.subTest(error=type(error).__name__),patch.object(retention,'hold_creator',side_effect=Held) as hold:
                with self.assertRaises(Held):
                    with retention.retain_creator_on_exit(owner):raise error
                hold.assert_called_once()
                self.assertTrue(owner.RETAINED_RECOVERY)

    def test_resolved_owner_propagates_failure_without_entering_hold(self):
        owner=SimpleNamespace(RETAINED_RECOVERY=[])
        with patch.object(retention,'hold_creator') as hold:
            with self.assertRaises(OSError):
                with retention.retain_creator_on_exit(owner):raise OSError('terminal write failed')
            hold.assert_not_called()

    def test_hold_source_catches_interrupts_and_diagnostic_failure(self):
        # Only bound the infinite loop in a test-local AST; keep its actual
        # try/except body. No production escape hatch or real Job is added.
        tree=ast.parse(inspect.getsource(retention.hold_creator));function=tree.body[0]
        loop=next(node for node in function.body if isinstance(node,ast.While))
        bounded=ast.For(target=ast.Name(id='_iteration',ctx=ast.Store()),
            iter=ast.Call(func=ast.Name(id='range',ctx=ast.Load()),args=[ast.Constant(4)],keywords=[]),
            body=loop.body,orelse=[])
        function.body[function.body.index(loop)]=bounded;ast.fix_missing_locations(tree)
        class Wait:
            def __init__(self):self.calls=0
            def wait(self):
                self.calls+=1
                if self.calls == 1:raise KeyboardInterrupt()
                if self.calls == 2:raise SystemExit(2)
        class BrokenStderr:
            def write(self,*args):raise OSError('diagnostic unavailable')
        wait=Wait();namespace={'_creator_event':wait,'sys':SimpleNamespace(stderr=BrokenStderr())}
        exec(compile(tree,'<bounded-hold-source-test>','exec'),namespace)
        namespace['hold_creator']({})
        self.assertEqual(wait.calls,3)  # first iteration tests failed diagnostic


if __name__ == '__main__':unittest.main()
