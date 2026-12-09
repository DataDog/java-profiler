---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 11:33:20 EST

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
| CPU Cores (start) | 77 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 11 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 68-77 cores)</summary>

```
1796833691 77
1796833696 77
1796833701 77
1796833706 77
1796833711 77
1796833716 77
1796833721 77
1796833726 77
1796833731 77
1796833736 77
1796833741 77
1796833746 77
1796833751 77
1796833756 77
1796833761 77
1796833766 77
1796833771 68
1796833776 68
1796833781 68
1796833786 68
```
</details>

---

