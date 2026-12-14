from model import FIRST_DRAFT, gain


def test_passband_is_flat():
    assert all(0.9 < gain(f) < 1.1 for f in (20e3, 40e3, 80e3, 100e3))


def test_corner_near_150_khz():
    assert abs(gain(150e3) - 0.707) < 0.03


def test_alias_to_40_khz_below_one_percent():
    assert gain(460e3) / gain(40e3) < 0.01


def test_first_draft_failed_its_own_criterion():
    assert gain(220e3, FIRST_DRAFT) / gain(40e3, FIRST_DRAFT) > 0.01
