ARG BASE_IMAGE
FROM ${BASE_IMAGE}

USER root
WORKDIR /data

COPY ./setup.sh /tmp/setup.sh
RUN /tmp/setup.sh