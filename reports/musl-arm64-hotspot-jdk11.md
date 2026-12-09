---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:49:22 EST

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
| CPU Cores (start) | 42 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 107 |
| Sample Rate | 1.78/sec |
| Health Score | 111% |
| Threads | 8 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 11 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 42-47 cores)</summary>

```
1796834766 42
1796834771 42
1796834776 42
1796834781 42
1796834786 42
1796834791 42
1796834796 42
1796834801 42
1796834806 42
1796834811 42
1796834816 42
1796834821 42
1796834826 42
1796834831 42
1796834836 47
1796834841 47
1796834846 47
1796834851 47
1796834856 47
1796834861 47
```
</details>

---

