---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-14 11:19:42 EST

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
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 12 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 10 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 80-84 cores)</summary>

```
1797264816 84
1797264821 84
1797264826 84
1797264831 84
1797264836 84
1797264842 82
1797264847 82
1797264852 82
1797264857 82
1797264862 82
1797264867 82
1797264872 82
1797264877 80
1797264882 80
1797264887 82
1797264892 82
1797264897 82
1797264902 80
1797264907 80
1797264912 80
```
</details>

---

