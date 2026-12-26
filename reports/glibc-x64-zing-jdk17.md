---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-26 05:52:48 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 20 |
| CPU Cores (end) | 13 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 7 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 7 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (4 unique values: 13-20 cores)</summary>

```
1798282119 20
1798282124 20
1798282130 20
1798282135 20
1798282140 20
1798282145 20
1798282150 20
1798282155 17
1798282160 17
1798282165 17
1798282170 17
1798282175 17
1798282180 17
1798282185 17
1798282190 17
1798282195 17
1798282200 17
1798282205 17
1798282210 17
1798282215 17
```
</details>

---

