---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 04:50:55 EST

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
| CPU Cores (start) | 84 |
| CPU Cores (end) | 93 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 64 |
| Sample Rate | 1.07/sec |
| Health Score | 67% |
| Threads | 8 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 6 |
| Sample Rate | 0.10/sec |
| Health Score | 6% |
| Threads | 4 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (2 unique values: 84-93 cores)</summary>

```
1797500741 84
1797500746 84
1797500751 84
1797500756 84
1797500761 84
1797500766 84
1797500771 84
1797500776 84
1797500781 84
1797500786 84
1797500791 84
1797500796 84
1797500801 93
1797500806 93
1797500811 93
1797500816 93
1797500821 93
1797500826 93
1797500831 93
1797500836 93
```
</details>

---

