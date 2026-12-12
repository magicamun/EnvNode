# EnvNode: see repository LICENSE.
FROM python:3.12-slim

ENV PYTHONDONTWRITEBYTECODE=1 \
    PYTHONUNBUFFERED=1 \
    ARCHIVE_DB=/var/lib/envnode-test-archive/archive.sqlite3

WORKDIR /app/tools/test_archive
COPY tools/test_archive/requirements.txt ./
RUN pip install --no-cache-dir -r requirements.txt 'gunicorn>=23,<26' \
    && groupadd --system archive \
    && useradd --system --gid archive --no-create-home archive \
    && install -d -o archive -g archive /var/lib/envnode-test-archive

COPY LICENSE /app/LICENSE
COPY tools/test_archive/*.py tools/test_archive/archive.css tools/test_archive/import.js ./
COPY firmware/testboard/boards/ /app/firmware/testboard/boards/
COPY firmware/hardware-profiles/images/ /app/firmware/hardware-profiles/images/
COPY docs/site/assets/testboard/v1/*.svg /app/docs/site/assets/testboard/v1/
RUN chmod -R a+rX /app

USER archive
EXPOSE 8088
CMD ["gunicorn", "--bind", "0.0.0.0:8088", "--workers", "2", "--worker-tmp-dir", "/tmp", "app:create_app()"]
