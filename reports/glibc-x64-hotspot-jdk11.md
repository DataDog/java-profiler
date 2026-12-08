---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 16:04:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 11 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 61-63 cores)</summary>

```
1796763602 61
1796763607 61
1796763612 61
1796763617 61
1796763622 61
1796763627 61
1796763632 61
1796763637 61
1796763642 61
1796763647 61
1796763652 61
1796763657 61
1796763662 61
1796763667 61
1796763672 61
1796763677 61
1796763682 61
1796763687 61
1796763692 63
1796763697 63
```
</details>

---

