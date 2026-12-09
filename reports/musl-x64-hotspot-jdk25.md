---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 19:44:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 50 |
| CPU Cores (end) | 61 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 60 |
| Sample Rate | 1.00/sec |
| Health Score | 62% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 6 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 50-61 cores)</summary>

```
1796776695 50
1796776700 50
1796776705 50
1796776710 50
1796776715 50
1796776721 50
1796776726 50
1796776731 50
1796776736 50
1796776741 52
1796776746 52
1796776751 52
1796776756 52
1796776761 52
1796776766 52
1796776771 52
1796776776 52
1796776781 52
1796776786 52
1796776791 52
```
</details>

---

