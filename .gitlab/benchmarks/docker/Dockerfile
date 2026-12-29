# CI passes BASE_BENCHMARK_IMAGE_NAME from ../images.yml; keep this default on the same digest.
ARG BASE_IMAGE=registry.ddbuild.io/images/base/gbi-ubuntu_2404:release@sha256:e30b7689c5cc569e6265b7b306e437928eb8da649cd91b97b99e33db13e860d4
FROM ${BASE_IMAGE}

USER root
WORKDIR /data

COPY ./setup.sh /tmp/setup.sh
RUN /tmp/setup.sh