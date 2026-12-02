"""Best effort evidence and inescapable natural ownership wait; no SDK imports."""
import json,time

def remember_error(errors,stage,error):
    errors.append(dict(stage=stage,error=repr(error)))

def attempt(errors,stage,action):
    try:
        action()
        return True
    except BaseException as error:
        remember_error(errors,stage,error)
        return False

def forward_cancel(paths,reason,errors,stamp):
    # Ordered outer-stop first; missing future worker directories are not IO errors.
    # Each existing exact channel is attempted independently on every pass.
    for path in paths:
        def write(path=path):
            if path.parent.exists():
                path.write_text(json.dumps(dict(reason=reason,utc=stamp())),encoding='utf8')
        attempt(errors,'cancel_channel:'+str(path),write)

def wait_naturally(child,service,errors,pause=.1):
    # Every exception is recorded, including repeated interrupts; never give up
    # ownership and never terminate/kill. service itself is protected as well.
    while True:
        attempt(errors,'owner_wait_service',service)
        try:
            return child.wait(timeout=pause)
        except TimeoutError:
            pass
        except Exception as error:
            # subprocess.TimeoutExpired is not a builtin TimeoutError.
            if type(error).__name__!='TimeoutExpired':
                remember_error(errors,'owner_wait',error)
        except BaseException as error:
            remember_error(errors,'owner_wait',error)
