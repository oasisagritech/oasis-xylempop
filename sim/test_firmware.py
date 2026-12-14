from check_firmware import check


def test_sketches_type_check():
    assert check() == []
