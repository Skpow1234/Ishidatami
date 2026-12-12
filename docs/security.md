# Ishidatami - Security notes

## Security notes

- Input widget: bound buffer length; no unbounded paste growth.
- Do not shell out from confirm “yes”.
- Treat key events as untrusted sequences; they are expected to be capped upstream, but do not rely on it (Ishidatami never calls Kuchi directly).
