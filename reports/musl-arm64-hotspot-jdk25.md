---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 09:31:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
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
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 10 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 10 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796912772 30
1796912777 30
1796912782 30
1796912787 30
1796912792 30
1796912797 30
1796912802 30
1796912807 30
1796912812 30
1796912817 30
1796912822 30
1796912827 30
1796912832 30
1796912837 30
1796912842 30
1796912847 30
1796912852 30
1796912857 30
1796912862 30
1796912867 30
```
</details>

---

