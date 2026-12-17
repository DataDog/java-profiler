# Copyright 2026, Datadog, Inc.

"""Use the GitLab slack-notifier image's client and existing Slack identity."""

import sys


def post(channel, message):
    # The pinned postmessage CLI discards the response. Reuse its client and
    # credential lookup, but check Slack's verdict before reporting success.
    from slack_notifier.postmessage import SlackClient, ssm_parameter

    try:
        client = SlackClient(ssm_parameter("slack-notifier.slack_api_token"))
        response = client.api_call("chat.postMessage", channel=channel, text=message,
                                   link_names=True, as_user=False, username="Gitlab CI",
                                   icon_emoji=":gitlab:", timeout=10)
    except Exception as error:
        # SDK exceptions can contain request or response data. Log only the type.
        print(f"Slack API call did not complete ({type(error).__name__}).", file=sys.stderr)
        return 1
    if response.get("ok") is not True:
        # Slack's error code (not_in_channel, missing_scope, ...) says which
        # side is misconfigured; it is an enum, not message content.
        print(f"Slack rejected the release alert ({response.get('error')}). "
              "Check that the notifier can post to the channel.", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(post(*sys.argv[1:]))
