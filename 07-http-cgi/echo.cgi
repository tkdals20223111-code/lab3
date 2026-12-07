#!/bin/sh
printf 'Content-Type: text/plain; charset=utf-8\r\n\r\n'
printf 'method=%s\n' "$REQUEST_METHOD"
printf 'query=%s\n' "$QUERY_STRING"
printf 'length=%s\n' "$CONTENT_LENGTH"
printf 'type=%s\n' "$CONTENT_TYPE"
printf 'body='
cat
printf '\n'
