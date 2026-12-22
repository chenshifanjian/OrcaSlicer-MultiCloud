# SPDX-License-Identifier: AGPL-3.0-only
# Only run inside the disconnected test namespace with temporary HOME.
import sys
if __name__ == '__main__':
    sys.path.insert(0, '/app')
    from cloud_panel import snap, publish_routes
    assert snap(on_ready=publish_routes).get('opened')
