# Ishidatami - Security notes

## Security notes

- Input widget: bound buffer length; no unbounded paste growth.
- Do not shell out from confirm “yes”.
- Treat key events as untrusted sequences already capped by Kuchi.
