# SPDX-License-Identifier: AGPL-3.0-only
"""Run only in the disconnected SDK test sandbox with temporary HOME."""
import json, subprocess, sys

def main():
    reqs=[{'action':'status'},{'action':'refresh'},
          {'action':'login','phone':'','code':''},
          {'action':'send_sms','phone':'invalid'},
          {'action':'login','phone':[]}, {'action':'logout'}, {'action':'close'}]
    proc=subprocess.run(sys.argv[1:],input='\n'.join(map(json.dumps,reqs))+'\n',
                        text=True,capture_output=True,timeout=20)
    assert proc.returncode==0,proc.stderr
    replies=[json.loads(s[9:]) for s in proc.stdout.splitlines() if s.startswith('MC_FLASH ')]
    assert len(replies)==7,replies
    assert replies[0]=={'event':'ready','ok':True}
    assert replies[1]['ok'] and not replies[1]['authenticated']
    assert not replies[2]['ok'] and '尚未登录' in replies[2]['message']
    assert all(not r['ok'] for r in replies[3:6])
    assert replies[6]['ok'] and not replies[6]['authenticated']
    assert all('accessToken' not in str(r) for r in replies)
    print('Real Flash SDK: ready, status, unauthenticated refresh, invalid inputs, logout, EOF passed')

if __name__=='__main__':main()
