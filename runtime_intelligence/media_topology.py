"""Best-effort media-controller inspection; unavailable hardware is NOT a failure."""
import glob, os
def inspect_media(devices=None):
    devices = devices or sorted(glob.glob('/dev/media*'))
    if not devices: return {"status":"WARNING","reason":"no /dev/media* devices found","devices":[]}
    result=[]
    for path in devices:
        result.append({"path":path,"exists":os.path.exists(path),"status":"PASS" if os.path.exists(path) else "WARNING","note":"ioctl inspection requires Linux media headers and permissions"})
    return {"status":"PASS","devices":result}
