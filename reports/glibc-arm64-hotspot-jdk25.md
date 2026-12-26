---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-26 00:04:14 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 12 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 39 |
| Sample Rate | 0.65/sec |
| Health Score | 41% |
| Threads | 11 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1798261256 30
1798261261 30
1798261266 30
1798261271 30
1798261276 30
1798261281 30
1798261286 30
1798261291 30
1798261296 30
1798261301 30
1798261306 30
1798261311 30
1798261316 30
1798261321 30
1798261326 30
1798261331 30
1798261336 30
1798261341 30
1798261346 30
1798261351 30
```
</details>

---

