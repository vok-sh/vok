# The context of ssl: its options are properties that set those of the C class below it.
import ssl
c = ssl.create_default_context(cadata=None); print(c.verify_mode, c.check_hostname, c.minimum_version)
c.minimum_version = ssl.TLSVersion.TLSv1_3; c.verify_flags |= ssl.VERIFY_X509_STRICT; c.check_hostname = False; c.verify_mode = ssl.CERT_NONE; c.options |= ssl.OP_NO_TICKET
print(c.minimum_version, bool(c.verify_flags & ssl.VERIFY_X509_STRICT), c.verify_mode, bool(c.options & ssl.OP_NO_TICKET), ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT).verify_mode)
try: c.check_hostname = True; c.verify_mode = ssl.CERT_NONE
except ValueError as e: print(e)
