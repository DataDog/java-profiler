---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 05:09:33 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 11 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 46-61 cores)</summary>

```
1796983502 61
1796983507 61
1796983512 61
1796983517 61
1796983522 61
1796983527 46
1796983532 46
1796983537 46
1796983542 46
1796983547 46
1796983552 46
1796983557 46
1796983563 46
1796983568 46
1796983573 46
1796983578 46
1796983583 46
1796983588 46
1796983593 46
1796983598 46
```
</details>

---

