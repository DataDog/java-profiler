---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-21 06:06:40 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 8 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 44-47 cores)</summary>

```
1797850842 47
1797850847 44
1797850852 44
1797850857 44
1797850862 44
1797850867 44
1797850872 44
1797850877 44
1797850882 44
1797850887 44
1797850893 44
1797850898 44
1797850903 44
1797850908 44
1797850913 44
1797850918 44
1797850923 44
1797850928 44
1797850933 44
1797850938 44
```
</details>

---

