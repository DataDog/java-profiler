---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 21:50:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 9 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 7 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1797562037 25
1797562042 25
1797562047 25
1797562052 25
1797562057 25
1797562062 25
1797562067 25
1797562072 25
1797562078 25
1797562083 25
1797562088 25
1797562093 25
1797562098 25
1797562103 30
1797562108 30
1797562113 30
1797562118 30
1797562123 30
1797562128 30
1797562133 30
```
</details>

---

