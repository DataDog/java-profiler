---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 13:35:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 104 |
| Sample Rate | 1.73/sec |
| Health Score | 108% |
| Threads | 10 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 9 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 32-64 cores)</summary>

```
1797877868 32
1797877873 32
1797877878 32
1797877883 64
1797877888 64
1797877893 64
1797877898 64
1797877903 64
1797877908 44
1797877913 44
1797877918 44
1797877923 44
1797877928 44
1797877933 44
1797877938 44
1797877943 44
1797877948 44
1797877953 44
1797877958 44
1797877963 44
```
</details>

---

