#!/usr/bin/env python3
"""Scan one RFC1918 /24 for open Solarman V5 TCP/8899 endpoints."""
import argparse, concurrent.futures, ipaddress, socket, sys
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('local_ip',help='IP of the computer/board, e.g. 192.168.25.136')
    ap.add_argument('--timeout',type=float,default=0.4)
    ap.add_argument('--workers',type=int,default=32)
    ap.add_argument('--gateway',default='')
    args=ap.parse_args()
    try:
        local=ipaddress.ip_address(args.local_ip)
        if not isinstance(local,ipaddress.IPv4Address) or not (local in ipaddress.ip_network('10.0.0.0/8') or local in ipaddress.ip_network('172.16.0.0/12') or local in ipaddress.ip_network('192.168.0.0/16')): raise ValueError('local address must be RFC1918 IPv4')
        net=ipaddress.ip_network(str(local)+'/24',strict=False)
        gateway=ipaddress.ip_address(args.gateway) if args.gateway else None
        hosts=[str(ip) for ip in net.hosts() if ip!=local and ip!=gateway]
    except ValueError as exc: print('ERROR:',exc,file=sys.stderr); return 2
    def probe(host):
        sock=socket.socket(socket.AF_INET,socket.SOCK_STREAM); sock.settimeout(args.timeout)
        try: return host if sock.connect_ex((host,8899))==0 else None
        finally: sock.close()
    print('Scanning',net,'TCP/8899 from',local,'(open port is candidate only)')
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as pool: found=sorted(x for x in pool.map(probe,hosts) if x)
    for host in found: print('OPEN',host+':8899')
    print('Done:',len(found),'open endpoint(s)'); return 0
if __name__=='__main__': raise SystemExit(main())
