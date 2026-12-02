"""Small policy tests with injected facts; never launch Native or open a Job."""
from datetime import datetime, timezone, timedelta
import unittest
from policy import TASK, THREAD, WINDOW_END, START_FREE_KIB, RUN_FREE_KIB, START_DISK, RUN_DISK
from policy import resources, lease_admission, output_boundary


class AdmissionTests(unittest.TestCase):
    def test_lease_requires_current_owner_and_explicit_task(self):
        now = datetime(2026, 12, 2, 19, tzinfo=timezone.utc)
        end = WINDOW_END - timedelta(minutes=8)
        good = dict(schema='sdk-heavy-build-lease-v1', state='held', ownerThreadId=THREAD,
                    ownerTask=TASK, grantedTasks=[TASK])
        lease_admission(good, now, end)
        for field, value in [('schema','other'),('state','released'),('ownerThreadId','foreign'),
                             ('ownerTask','old-producer'),('grantedTasks',[]),('grantedTasks',TASK)]:
            with self.subTest(field=field), self.assertRaises(ValueError):
                lease_admission(dict(good, **{field:value}), now, end)
        for deadline in [now, now-timedelta(seconds=1), WINDOW_END, WINDOW_END+timedelta(seconds=1)]:
            with self.subTest(deadline=deadline), self.assertRaises(ValueError):
                lease_admission(good, now, deadline)

    def test_memory_and_disk_boundaries_are_exact(self):
        resources(START_FREE_KIB, START_DISK, starting=True)
        resources(RUN_FREE_KIB+1, RUN_DISK+1, starting=False)
        for memory, disk, starting in [(START_FREE_KIB-1,START_DISK,True),
                (START_FREE_KIB,START_DISK-1,True),(RUN_FREE_KIB,RUN_DISK,False),
                (RUN_FREE_KIB+1,RUN_DISK,False),(RUN_FREE_KIB+1,RUN_DISK-1,False),(True,START_DISK,True),
                (START_FREE_KIB,float(START_DISK),True),(None,RUN_DISK,False)]:
            with self.subTest(memory=memory,disk=disk), self.assertRaises(ValueError):
                resources(memory,disk,starting=starting)

    def test_output_cannot_escape_own_fresh_build_root(self):
        good='D:/Codex/tmp/'+TASK+'/native-0123456789ab-r1'
        self.assertEqual(output_boundary(good).name,'native-0123456789ab-r1')
        for path in ['D:/Codex/repos/OrcaSlicer','D:/Codex/tmp/foreign/native-0123456789ab-r1',
                     good+'/child',good+'/../escape',good.replace('-r1','-r0')]:
            with self.subTest(path=path), self.assertRaises(ValueError): output_boundary(path)


if __name__ == '__main__':
    unittest.main()
