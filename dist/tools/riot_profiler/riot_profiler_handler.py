# Copyright (C) 2025 Orange
#
# This file is subject to the terms and conditions of the GNU Lesser
# General Public License v2.1. See the file LICENSE in the top level
# directory for more details.
#
# @author      Bastien Buil <bastien.buil@orange.com>
#
# TODO Manage time overload when tick doing full loop

from dataclasses import dataclass
from abc import abstractmethod
import json
import argparse


@dataclass
class Span:
    """
    Time periode delemited by a startTime and a endTime
    """

    startTime: int
    endTime: int
    spanName: str
    sharedTimeWithChild: int

    def getTime(self):
        res = self.endTime - self.startTime - self.sharedTimeWithChild
        if res < 0:
            print(f"Invalid time: time is negative for {self}")
        return res


@dataclass
class ProfilerEvent:
    tick: int
    type: str
    file: str
    arg: int
    pid: int


@dataclass
class SpanRule:
    @abstractmethod
    def match(event, rule, events) -> Span:
        pass


"""
Rules require that the events are ordered by time
"""


class MatchWithPrevious(SpanRule):
    """
    Rule to create a span when meeting endEvent and having previously met startEvent
    """

    def __init__(self, startEvent, endEvent, spanName):
        self.startEvent: str = startEvent
        self.endEvent: str = endEvent
        self.spanName: str = spanName

    def match(self, event, events) -> Span:
        if event.type != self.endEvent:
            return None

        event_index = events.index(event)

        for prev_event in events[event_index::-1]:
            if prev_event.tick < event.tick and prev_event.type == self.startEvent:
                return Span(prev_event.tick, event.tick, self.spanName, 0)
        return None


class MatchWithPreviousUnless(SpanRule):
    """
    Rule to create a span when meeting endEvent and having previously met startEvent, unless another event (unlessEvent) has been met since having seen startEvent
    """

    def __init__(self, startEvent, endEvent, unlessEvent, spanName):
        self.startEvent: str = startEvent
        self.endEvent: str = endEvent
        self.unlessEvent: str = unlessEvent
        self.spanName: str = spanName

    def match(self, event, events) -> Span:
        if event.type != self.endEvent:
            return None

        event_index = events.index(event)

        for prev_event in events[event_index::-1]:
            if prev_event.tick < event.tick and prev_event.type == self.unlessEvent:
                return None
            if prev_event.tick < event.tick and prev_event.type == self.startEvent:
                return Span(prev_event.tick, event.tick, self.spanName, 0)
        return None


class MathRuleAsInstant(SpanRule):
    """
    Rule to create a span using the given rule and making the created spans as instant (endTime = Start Time)
    """

    def __init__(self, rule: SpanRule):
        self.rule = rule

    def match(self, event, events) -> Span:
        span = self.rule.match(event, events)
        if span is None:
            return None
        span.endTime = span.startTime
        return span


class MathRuleBetween(SpanRule):
    """
    Create span using the given rule if the event to match is between parentStart and parentEnd events
    """

    def __init__(self, rule: SpanRule, parentStartEvent: str, parentEndEvent: str):
        self.rule = rule
        self.parentStartEvent = parentStartEvent
        self.parentEndEvent = parentEndEvent

    def match(self, event, events) -> Span:
        found = False
        event_index = events.index(event)
        for prev_event in events[event_index::-1]:
            if prev_event.tick < event.tick and prev_event.type == self.parentEnd:
                return None
            if prev_event.tick < event.tick and prev_event.type == self.parentStart:
                found = True
                break

        if not found:
            return None
        return self.rule.match(event, events)


spanRuleDB: list[SpanRule] = [
    MatchWithPrevious(
        "TINYCONTAINER_INIT",
        "TINYCONTAINER_INIT_END",
        "tinycontainer;initTinyContainer",
    ),
    MatchWithPrevious(
        "TINYCONTAINER_LOAD_CONTAINER",
        "TINYCONTAINER_LOAD_CONTAINER_END",
        "tinycontainer;loadContainer",
    ),
    MatchWithPrevious(
        "TINYCONTAINER_MEMMGR_CHECK_METADATA",
        "TINYCONTAINER_MEMMGR_CHECK_METADATA_END",
        "tinycontainer;loadContainer;checkMetadata",
    ),
    MatchWithPrevious(
        "TINYCONTAINER_START_CONTAINER",
        "TINYCONTAINER_START_CONTAINER_END",
        "tinycontainer;startContainer",
    ),
    # Runtime events
    MatchWithPrevious(
        "TINYCONTAINER_CONTAINER_THREAD_CREATED",
        "TINYCONTAINER_CONTAINER_LOADED",
        "tinycontainer;runtime;loadContainerInRuntime",
    ),
    MatchWithPrevious(
        "TINYCONTAINER_CONTAINER_LOADED",
        "TINYCONTAINER_RUNTIME_STARTED",
        "tinycontainer;runtime;initWatchDogs",
    ),
    MatchWithPrevious(
        "TINYCONTAINER_RUNTIME_STARTED",
        "TINYCONTAINER_CONTAINER_STARTED",
        "tinycontainer;runtime;containerStartFunction",
    ),
    MatchWithPreviousUnless(
        "TINYCONTAINER_CONTAINER_STARTED",
        "TINYCONTAINER_CONTAINER_BEFORE_LOOP",
        "TINYCONTAINER_CONTAINER_LOOP",
        "tinycontainer;runtime;loopSetup",
    ),
    MatchWithPrevious(
        "TINYCONTAINER_CONTAINER_BEFORE_LOOP",
        "TINYCONTAINER_CONTAINER_LOOP",
        "tinycontainer;runtime;containerLoop",
    ),
    MathRuleAsInstant(
        MatchWithPreviousUnless(
            "TINYCONTAINER_CONTAINER_LOOP",
            "TINYCONTAINER_CONTAINER_BEFORE_LOOP",
            "TINYCONTAINER_CONTAINER_STARTED",
            "tinycontainer;runtime;waitLoop",
        )
    ),
    MatchWithPrevious(
        "TINYCONTAINER_CONTAINER_LOOP",
        "TINYCONTAINER_RUNTIME_STOPPED",
        "tinycontainer;runtime;runtimeStop",
    ),
    # Native In Loop Function
    MathRuleBetween(
        MatchWithPrevious(
            "TINYCONTAINER_CONTAINER_NATIVE_OPEN",
            "TINYCONTAINER_CONTAINER_NATIVE_OPEN_END",
            "tinycontainer;runtime;containerLoop;nativeOpen",
        ),
        "TINYCONTAINER_CONTAINER_BEFORE_LOOP",
        "TINYCONTAINER_CONTAINER_LOOP",
    ),
    MathRuleBetween(
        MatchWithPrevious(
            "TINYCONTAINER_CONTAINER_NATIVE_READ",
            "TINYCONTAINER_CONTAINER_NATIVE_READ_END",
            "tinycontainer;runtime;containerLoop;nativeRead",
        ),
        "TINYCONTAINER_CONTAINER_BEFORE_LOOP",
        "TINYCONTAINER_CONTAINER_LOOP",
    ),
    MathRuleBetween(
        MatchWithPrevious(
            "TINYCONTAINER_CONTAINER_NATIVE_WRITE",
            "TINYCONTAINER_CONTAINER_NATIVE_WRITE_END",
            "tinycontainer;runtime;containerLoop;nativeWrite",
        ),
        "TINYCONTAINER_CONTAINER_BEFORE_LOOP",
        "TINYCONTAINER_CONTAINER_LOOP",
    ),
    MathRuleBetween(
        MatchWithPrevious(
            "TINYCONTAINER_CONTAINER_NATIVE_CLOSE",
            "TINYCONTAINER_CONTAINER_NATIVE_CLOSE_END",
            "tinycontainer;runtime;containerLoop;nativeClose",
        ),
        "TINYCONTAINER_CONTAINER_BEFORE_LOOP",
        "TINYCONTAINER_CONTAINER_LOOP",
    ),
    # Native In start Function
    MathRuleBetween(
        MatchWithPrevious(
            "TINYCONTAINER_CONTAINER_NATIVE_OPEN",
            "TINYCONTAINER_CONTAINER_NATIVE_OPEN_END",
            "tinycontainer;runtime;containerStartFunction;nativeOpen",
        ),
        "TINYCONTAINER_RUNTIME_STARTED",
        "TINYCONTAINER_CONTAINER_STARTED",
    ),
    MathRuleBetween(
        MatchWithPrevious(
            "TINYCONTAINER_CONTAINER_NATIVE_READ",
            "TINYCONTAINER_CONTAINER_NATIVE_READ_END",
            "tinycontainer;runtime;containerStartFunction;nativeRead",
        ),
        "TINYCONTAINER_RUNTIME_STARTED",
        "TINYCONTAINER_CONTAINER_STARTED",
    ),
    MathRuleBetween(
        MatchWithPrevious(
            "TINYCONTAINER_CONTAINER_NATIVE_WRITE",
            "TINYCONTAINER_CONTAINER_NATIVE_WRITE_END",
            "tinycontainer;runtime;containerStartFunction;nativeWrite",
        ),
        "TINYCONTAINER_RUNTIME_STARTED",
        "TINYCONTAINER_CONTAINER_STARTED",
    ),
    MathRuleBetween(
        MatchWithPrevious(
            "TINYCONTAINER_CONTAINER_NATIVE_CLOSE",
            "TINYCONTAINER_CONTAINER_NATIVE_CLOSE_END",
            "tinycontainer;runtime;containerStartFunction;nativeClose",
        ),
        "TINYCONTAINER_RUNTIME_STARTED",
        "TINYCONTAINER_CONTAINER_STARTED",
    ),
]


class SerialProfiler:
    PROFILER_START_STRING = "!Profiler"

    def __init__(self):
        self.events: list[ProfilerEvent] = []

    def handle_line(self, line):  # TODO manage case of invalid json
        if self.PROFILER_START_STRING in line:
            try:
                obj = json.loads(
                    line[
                        line.index(self.PROFILER_START_STRING)
                        + len(self.PROFILER_START_STRING) :
                    ]
                )
                if "type" in obj and "tick" in obj and "arg" in obj and "pid" in obj:
                    event_type, file = obj["type"].split("|")
                    event = ProfilerEvent(
                        obj["tick"], event_type, file, obj["arg"], obj["pid"]
                    )
                    self.events.append(event)
                return True
            except Exception as ex:
                print(
                    f"Exception in Serial Profiler line handling: {repr(ex)} for line {line}\n"
                )
        return True

    def removeTimeFromMultiLevelSpan(spans: list[Span]):
        """
        This functions calculates times shared by its child span.
        A child span is a span intersecting the parent span and having 
        a spanName starting with the parent span name.
        """
        # TODO Optimized function: especially the required sort
        spans.sort(reverse=True, key=lambda span: len(span.spanName))
        for span in spans:
            for childSpan in spans:
                if (
                    span != childSpan
                    and (
                        span.startTime <= childSpan.startTime <= span.endTime
                        or span.startTime <= childSpan.endTime <= span.endTime
                    )
                    and childSpan.spanName.startswith(span.spanName)
                ):
                    span.sharedTimeWithChild += childSpan.getTime()
        spans.sort(key=lambda span: span.startTime)

    def outputToFlamegraph(self):
        spans: list[Span] = []
        print("Processing profiler events")
        print(self.events)
        for event in self.events:
            for rule in spanRuleDB:
                span = rule.match(event, self.events)
                if span:
                    spans.append(span)
        print(spans)
        SerialProfiler.removeTimeFromMultiLevelSpan(spans)
        with open("flamegraph", "w") as f:
            for span in spans:
                time = span.getTime()
                f.write(f"{span.spanName} {time}\n")


def main():
    """Parse arguments and run the serial terminal."""
    parser = argparse.ArgumentParser(description="Serial terminal for ttyACM devices")
    parser.add_argument("filename", "")
    args = parser.parse_args()
    profiler = SerialProfiler()
    with open(args.filename, "r", encoding="utf-8") as file:
        for line in file:
            profiler.handle_line(line)
    profiler.outputToFlamegraph()


if __name__ == "__main__":
    main()
