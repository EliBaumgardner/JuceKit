"""What a run does with the dev set so the plugin in it loads the build."""

from enum import Enum
from typing import Optional

from juceloader import project
from juceloader.daws.base import Daw, SessionHolding
from juceloader.plan import Plan


class SessionAction(Enum):
    """What a run does with the dev set: reopen it as it is, rewrite the identity of its plugin, add the plugin to it, or leave that to the user."""

    REOPEN = "reopen"
    UPDATE = "update"
    ADD = "add"
    BY_HAND = "by hand"


def holding(plan_obj: Plan, daw_adapter: Daw) -> Optional[SessionHolding]:
    """Read what the dev set holds of the plugin against the codes the build is configured with; None when there is no dev set."""
    if plan_obj.session is None:
        return None
    codes = project.read_codes(plan_obj.build_dir, plan_obj.plugin_target)
    return daw_adapter.plugin_formats_in_session(plan_obj.session, plan_obj.plugin_name, codes)


def action(plan_obj: Plan, held: Optional[SessionHolding], daw_adapter: Daw) -> SessionAction:
    """Decide what the run does with the dev set so the plugin in it loads the build."""
    if held is None:
        return SessionAction.BY_HAND
    if plan_obj.format in held.stale:
        return SessionAction.UPDATE if plan_obj.format in daw_adapter.editable_formats else SessionAction.BY_HAND
    if plan_obj.format in held.loadable:
        return SessionAction.REOPEN
    return SessionAction.ADD if plan_obj.format in daw_adapter.editable_formats else SessionAction.BY_HAND


def stale_description(plan_obj: Plan, held: SessionHolding) -> str:
    """Say which saved identity the dev set's plugin has and which the build has."""
    saved = held.stale[plan_obj.format].text()
    return f"the dev set's {plan_obj.plugin_name} ({plan_obj.format}) was saved as {saved} but the build is {held.expected.text()}"
